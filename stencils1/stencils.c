#include <stdint.h>

#define STENCIL_FUNCTION __attribute__((preserve_none))

// Use hidden visibility to force standard RIP-relative loads
// without GOT indirection.
extern const int cnp_data_hole_1 __attribute__((visibility("hidden")));
extern const int cnp_data_hole_2 __attribute__((visibility("hidden")));

extern void cnp_func_hole(void) STENCIL_FUNCTION;

#define DECLARE_STENCIL_OUTPUT(...) \
    typedef void(*stencil_output_fn)(__VA_ARGS__) STENCIL_FUNCTION; \
    stencil_output_fn stencil_output = (stencil_output_fn)&cnp_func_hole;

STENCIL_FUNCTION void load_int_reg1() {
    int a = cnp_data_hole_1;
    DECLARE_STENCIL_OUTPUT(int);
    stencil_output(a);
}

STENCIL_FUNCTION void load_int_reg2(int a) {
  int b = cnp_data_hole_2;
  DECLARE_STENCIL_OUTPUT(int, int);
  stencil_output(a, b);
}

STENCIL_FUNCTION void add_int1_int2(int a, int b) {
	int c = a + b;
	DECLARE_STENCIL_OUTPUT(int);
	stencil_output(c);
}

STENCIL_FUNCTION int return_int1(int a) {
    return a;
}
