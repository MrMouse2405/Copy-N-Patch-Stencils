import json
import re
import subprocess


def generate_stencils(obj_file, output_header):
    result = subprocess.run(
        ["objdump", "-dw", "-Mintel,x86-64", "--reloc", obj_file],
        capture_output=True,
        text=True,
    )

    stencils = {}
    current_func = None
    instructions = []

    # 1. Matches: "0000000000000000 <load_int_reg1>:"
    func_pattern = re.compile(r"^([0-9a-fA-F]+)\s+<([^>]+)>:")

    # 2. This is the magic regex. It handles both plain instructions and inline relocations.
    # Group 1: Instruction Address (e.g., "0")
    # Group 2: Hex Bytes (e.g., "41 bc 00 00 00 00")
    # Group 3: Optional Assembly text
    # Group 4: Optional Relocation Address (e.g., "2")
    # Group 5: Optional Relocation Type (e.g., "R_X86_64_32")
    # Group 6: Optional Symbol Name (e.g., "cnp_value_hole_1")
    line_pattern = re.compile(
        r"^\s*([0-9a-fA-F]+):\s+"  # Address
        r"((?:[0-9a-fA-F]{2}\s+)+)\s*"  # Hex Bytes
        r"(.*?)\s*"  # Assembly (non-greedy)
        r"(?:([0-9a-fA-F]+):\s+(R_[a-zA-Z0-9_]+)\s+(\S+))?$"  # Optional Inline Relocation
    )

    for line in result.stdout.splitlines():
        if line.strip() == "":
            continue

        func_match = func_pattern.match(line)
        if func_match:
            if current_func:
                stencils[current_func] = process_instructions(instructions)
            current_func = func_match.group(2)
            instructions = []
            continue

        if current_func:
            line_match = line_pattern.match(line)
            if line_match:
                inst_addr = int(line_match.group(1), 16)
                hex_bytes = line_match.group(2).strip().split()

                inst_data = {"addr": inst_addr, "bytes": hex_bytes, "reloc": None}

                # Check if the optional relocation groups were found on this line
                if line_match.group(5):
                    inst_data["reloc"] = {
                        "addr": int(line_match.group(4), 16),
                        "type": line_match.group(5),
                        "symbol": line_match.group(6),
                    }

                instructions.append(inst_data)

    if current_func:
        stencils[current_func] = process_instructions(instructions)

    # Optional: Print the JSON to verify
    print(json.dumps(stencils, sort_keys=True, indent=4))

    write_cpp_header(stencils, output_header)


def process_instructions(instructions):
    final_bytes = []
    holes = []

    for inst in instructions:
        # Stop copying if we hit the tail jump to the output hole
        if inst["reloc"] and "cnp_func_hole" in inst["reloc"]["symbol"]:
            break

        current_offset = len(final_bytes)
        final_bytes.extend(inst["bytes"])

        if inst["reloc"]:
            hole_offset_in_inst = inst["reloc"]["addr"] - inst["addr"]
            holes.append(
                {
                    "offset": current_offset + hole_offset_in_inst,
                    "type": inst["reloc"]["type"],
                    "symbol": inst["reloc"]["symbol"],
                    "rip_offset_from_hole": len(inst["bytes"]) - hole_offset_in_inst,
                }
            )

    return {"bytes": final_bytes, "holes": holes}


def write_cpp_header(stencils, output_header):
    with open(output_header, "w") as f:
        f.write("#pragma once\n#include <cstdint>\n\n")

        f.write(
            "enum class HoleSymbol { VALUE_1, VALUE_2, BRANCH_TRUE, BRANCH_FALSE, UNKNOWN };\n"
        )
        f.write("enum class RelocType { ABS32, PC32, ABS64, UNKNOWN };\n\n")

        f.write("struct StencilHole {\n")
        f.write("    std::size_t offset;\n")
        f.write("    HoleSymbol symbol;\n")
        f.write("    RelocType type;\n")
        f.write("    std::size_t rip_offset_from_hole;\n")
        f.write("};\n\n")

        for name, data in stencils.items():
            clean_name = name.replace(" ", "_")
            byte_str = ", ".join([f"0x{b}" for b in data["bytes"]])

            f.write(f"const uint8_t stencil_{clean_name}[] = {{{byte_str}}};\n")
            f.write(
                f"const std::size_t stencil_{clean_name}_len = {len(data['bytes'])};\n"
            )

            if len(data["holes"]) > 0:
                f.write(f"const StencilHole stencil_{clean_name}_holes[] = {{\n")
                for hole in data["holes"]:
                    sym = "HoleSymbol::UNKNOWN"
                    if "cnp_value_hole_1" in hole["symbol"]:
                        sym = "HoleSymbol::VALUE_1"
                    elif "cnp_value_hole_2" in hole["symbol"]:
                        sym = "HoleSymbol::VALUE_2"
                    elif "cnp_branch_true" in hole["symbol"]:
                        sym = "HoleSymbol::BRANCH_TRUE"
                    elif "cnp_branch_false" in hole["symbol"]:
                        sym = "HoleSymbol::BRANCH_FALSE"

                    rtype = "RelocType::UNKNOWN"
                    if "PC32" in hole["type"]:
                        rtype = "RelocType::PC32"
                    elif "32" in hole["type"]:
                        rtype = "RelocType::ABS32"
                    elif "64" in hole["type"]:
                        rtype = "RelocType::ABS64"

                    f.write(
                        f"    {{{hole['offset']}, {sym}, {rtype}, {hole['rip_offset_from_hole']}}},\n"
                    )
                f.write("};\n")
            else:
                f.write(f"const StencilHole* stencil_{clean_name}_holes = nullptr;\n")

            f.write(
                f"const std::size_t stencil_{clean_name}_num_holes = {len(data['holes'])};\n\n"
            )


if __name__ == "__main__":
    generate_stencils("stencils.o", "jit_stencils.h")
