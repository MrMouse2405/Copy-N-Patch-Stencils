#include <stdint.h>

#define __ghccc __attribute__((preserve_none))
// Define it cleanly with uppercase to denote a macro
#define MUSTTAIL __attribute__((musttail))

// --- Data Islands for Values ---
extern const int cnp_data_hole_1 __attribute__((visibility("hidden")));
extern const int cnp_data_hole_2 __attribute__((visibility("hidden")));

// --- Data Islands for Branch Continuations ---
extern const uintptr_t cnp_branch_true __attribute__((visibility("hidden")));
extern const uintptr_t cnp_branch_false __attribute__((visibility("hidden")));

extern void cnp_func_hole(void) __ghccc;

#define DECLARE_STENCIL_OUTPUT(...) \
  typedef void(*stencil_output_fn)(__VA_ARGS__) __ghccc; \
  stencil_output_fn stencil_output = (stencil_output_fn)&cnp_func_hole;

// ==========================================
// Linear Stencils
// ==========================================

void __ghccc load_int_reg1() {
    int a = cnp_data_hole_1;
    DECLARE_STENCIL_OUTPUT(int);
    stencil_output(a);
}

void __ghccc load_int_reg2(int a) {
    int b = cnp_data_hole_2;
    DECLARE_STENCIL_OUTPUT(int, int);
    stencil_output(a, b);
}

void __ghccc add_int1_int2(int a, int b) {
    int c = a + b;
    DECLARE_STENCIL_OUTPUT(int);
  	stencil_output(c);
}

int __ghccc return_int1(int a) {
    return a;
}

// ==========================================
// Branching Stencils
// ==========================================

void __ghccc branch_if_zero(int a) {
    if (a == 0) {
        MUSTTAIL return ((void(* __ghccc)(int))cnp_branch_true)(a);
    } else {
        MUSTTAIL return ((void(* __ghccc)(int))cnp_branch_false)(a);
    }
}
