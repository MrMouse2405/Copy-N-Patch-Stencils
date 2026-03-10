#include <cstdint>
#include <cstring>     // For std::memcpy
#include <type_traits> // For std::is_floating_point_v

#define __ghccc __attribute__((preserve_none))
#define MUSTTAIL __attribute__((musttail))


// 1. External Holes (Strict C Linkage so the absolute relocations stay clean)
extern "C" {
    char cnp_value_hole_1[65536];
    char cnp_value_hole_2[65536];
    char cnp_branch_true_hole[65536];
    char cnp_branch_false_hole[65536];
    void cnp_func_hole(void) __ghccc;
}

// 2. Templated Hole Fetchers (Replaces the STENCIL_HOLE macro)
template <typename T>
inline T get_hole_1() {
    uintptr_t addr = reinterpret_cast<uintptr_t>(&cnp_value_hole_1);

    if constexpr (std::is_floating_point_v<T>) {
        // FLOATS: Safely type-pun the raw address bits into the float register.
        // This forces Clang to load the bits without generating math conversion instructions.
        T float_val;
        std::memcpy(&float_val, &addr, sizeof(T));
        return float_val;
    } else {
        // INTEGERS: static_cast explicitly tells C++ we intend to truncate
        // the 64-bit address down to our 32-bit (or smaller) type.
        return static_cast<T>(addr);
    }
}

template <typename T>
inline T get_hole_2() {
    uintptr_t addr = reinterpret_cast<uintptr_t>(&cnp_value_hole_2);

    if constexpr (std::is_floating_point_v<T>) {
        T float_val;
        std::memcpy(&float_val, &addr, sizeof(T));
        return float_val;
    } else {
        return static_cast<T>(addr);
    }
}

// 3. Templated Output Caster (Replaces DECLARE_STENCIL_OUTPUT macro)
template <typename... Args>
inline auto get_output() {
    using out_fn = void __ghccc(*)(Args...);
    return reinterpret_cast<out_fn>(&cnp_func_hole);
}

// ==========================================
// The Templated Stencils!
// ==========================================

template <typename T>
void load_reg1_template(void) __ghccc {
    T a = get_hole_1<T>();
    get_output<T>()(a); // Fall-through
}

template <typename T>
void load_reg2_template(T a) __ghccc {
    T b = get_hole_2<T>();
    get_output<T,T>()(a,b); // Fall-through
}

template <typename T>
void add_regs_template(T a, T b) __ghccc {
    T c = a + b;
    get_output<T>()(c); // Fall-through
}

template <typename T>
void __ghccc branch_if_zero_template(T a) {
    using branch_fn = void __ghccc(*)(T);
    if (a == 0) {
        branch_fn target = reinterpret_cast<branch_fn>(reinterpret_cast<uintptr_t>(&cnp_branch_true_hole));
        MUSTTAIL return target(a); // Native C++ attribute!
    } else {
        branch_fn target = reinterpret_cast<branch_fn>(reinterpret_cast<uintptr_t>(&cnp_branch_false_hole));
        MUSTTAIL return target(a);
    }
}

// ==========================================
// Explicit Instantiations for the JIT Engine
// ==========================================
// This forces the C++ compiler to generate the exact machine code blocks
// and exports them with simple C-style names for your objdump script.

extern "C" {
    // Integer stencils
    void __ghccc load_int_reg1(void) { load_reg1_template<int>(); }
    void __ghccc load_int_reg2(int a) { load_reg2_template<int>(a); }
    void __ghccc add_int_int(int a, int b) { add_regs_template<int>(a, b); }
    void __ghccc branch_if_zero_int(int a) { branch_if_zero_template<int>(a); }

    // // Float stencils (Generated for free!)
    // void __ghccc load_float_reg1(void) { load_reg1_template<float>(); }
    // void __ghccc add_float_float(float a, float b) { add_regs_template<float>(a, b); }
    // void __ghccc branch_if_zero_float(float a) { branch_if_zero_template<float>(a); }
}
