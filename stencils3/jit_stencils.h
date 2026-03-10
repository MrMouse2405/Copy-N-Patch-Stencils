#pragma once
#include <cstdint>

enum class HoleSymbol { VALUE_1, VALUE_2, BRANCH_TRUE, BRANCH_FALSE, UNKNOWN };
enum class RelocType { ABS32, PC32, ABS64, UNKNOWN };

struct StencilHole {
    std::size_t offset;
    HoleSymbol symbol;
    RelocType type;
    std::size_t rip_offset_from_hole;
};

const uint8_t stencil_load_int_reg1[] = {0x41, 0xbc, 0x00, 0x00, 0x00, 0x00};
const std::size_t stencil_load_int_reg1_len = 6;
const StencilHole stencil_load_int_reg1_holes[] = {
    {2, HoleSymbol::VALUE_1, RelocType::ABS32, 4},
};
const std::size_t stencil_load_int_reg1_num_holes = 1;

const uint8_t stencil_load_int_reg2[] = {0x41, 0xbd, 0x00, 0x00, 0x00, 0x00};
const std::size_t stencil_load_int_reg2_len = 6;
const StencilHole stencil_load_int_reg2_holes[] = {
    {2, HoleSymbol::VALUE_2, RelocType::ABS32, 4},
};
const std::size_t stencil_load_int_reg2_num_holes = 1;

const uint8_t stencil_add_int_int[] = {0x45, 0x01, 0xec};
const std::size_t stencil_add_int_int_len = 3;
const StencilHole* stencil_add_int_int_holes = nullptr;
const std::size_t stencil_add_int_int_num_holes = 0;

const uint8_t stencil_branch_if_zero_int[] = {0x45, 0x85, 0xe4, 0x0f, 0x85, 0x00, 0x00, 0x00, 0x00, 0x45, 0x31, 0xe4, 0xe9, 0x00, 0x00, 0x00, 0x00};
const std::size_t stencil_branch_if_zero_int_len = 17;
const StencilHole stencil_branch_if_zero_int_holes[] = {
    {5, HoleSymbol::BRANCH_FALSE, RelocType::ABS32, 4},
    {13, HoleSymbol::BRANCH_TRUE, RelocType::ABS32, 4},
};
const std::size_t stencil_branch_if_zero_int_num_holes = 2;

