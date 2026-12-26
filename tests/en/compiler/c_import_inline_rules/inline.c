/* Which definition an inline function gives (C17 6.7.4p7; GCC manual,
   "An Inline Function is As Fast As a Macro"), and records aligned above
   eight bytes. */
#include "library.h"
#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)

extern inline int shared(int x);
int replaced(int x) { return x + 1; }

typedef struct __attribute__((aligned(32))) { int a; char b; } block;
_Static_assert(sizeof(block) == 32 && _Alignof(block) == 32, "aligned");
block block_make(int a) { block b = { a, 'b' }; return b; }
int block_read(block b) { return b.a + (b.b == 'b' && ((unsigned long long)&b & 31) == 0 ? 0 : 1000); }

int inline_definitions(void) {
    int (*volatile f)(int) = shared;
    CHECK(used(1) == 2 && f(5) == 15);
    int (*volatile g)(int) = replaced;
    CHECK(g(1) == 2);
    block many[2] = { block_make(3), block_make(4) };
    CHECK((char *)&many[1] - (char *)&many[0] == 32 && block_read(many[1]) == 4);
    return 0;
}

unsigned long long stack_place(void) {
#if defined(__x86_64__)
    register unsigned long long sp __asm__("rsp");
#else
    register unsigned long long sp __asm__("sp");
#endif
    int here;
    unsigned long long at = (unsigned long long)&here;
    (void)sp;
    return at != 0;
}
