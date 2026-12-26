/* `asm` that names labels, functions and x87 registers, `asm` outside
   functions, and the jumps __builtin_setjmp and setjmp make (GCC manual,
   "Extended Asm", "Basic Asm", "Nonlocal Gotos"). Each function returns 0,
   or the line that failed. */
#include <setjmp.h>
#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)

#if defined(__x86_64__)
__asm__(".text\n.globl flow_twice\n"
#ifdef __APPLE__
        "_flow_twice:\n"
#else
        "flow_twice:\n"
#endif
        "leal (%rdi,%rdi), %eax\nret\n");
#elif defined(__aarch64__)
__asm__(".text\n.globl flow_twice\n.p2align 2\n"
#ifdef __APPLE__
        "_flow_twice:\n"
#else
        "flow_twice:\n"
#endif
        "add w0, w0, w0\nret\n");
#endif
extern int flow_twice(int);

static int answer(void) { return 42; }

int flow_file_text(void) { CHECK(flow_twice(21) == 42); return 0; }

static int sign(long x) {
#if defined(__x86_64__)
    __asm__ goto("testq %0, %0\n\tjs %l[negative]\n\tjz %l1" : : "r"(x) : "cc" : zero, negative);
#elif defined(__aarch64__)
    __asm__ goto("cmp %0, #0\n\tb.lt %l[negative]\n\tcbz %0, %l1" : : "r"(x) : "cc" : zero, negative);
#endif
    return 1;
zero:
    return 0;
negative:
    return -1;
}

int flow_goto(void) { CHECK(sign(5) == 1 && sign(0) == 0 && sign(-3) == -1); return 0; }

int flow_symbol(void) {
    int r;
#if defined(__x86_64__)
    __asm__("call %P1" : "=a"(r) : "i"(answer) : "rcx", "rdx", "rsi", "rdi", "r8", "r9", "r10", "r11", "memory", "cc");
#elif defined(__aarch64__)
    register int w0 __asm__("w0");
    __asm__("bl %1" : "=r"(w0) : "S"(answer) : "x30", "memory", "cc", "x1", "x2", "x3", "x4", "x5", "x6", "x7", "x8", "x9", "x10",
            "x11", "x12", "x13", "x14", "x15", "x16", "x17");
    r = w0;
#endif
    CHECK(r == 42);
    return 0;
}

int flow_x87(void) {
#if defined(__x86_64__)
    long double root, x = 144.0L;
    double sine, cosine;
    __asm__("fsqrt" : "=t"(root) : "0"(x));
    CHECK(root == 12.0L);
    __asm__("fsincos" : "=t"(cosine), "=u"(sine) : "0"(0.0));
    CHECK(sine == 0.0 && cosine == 1.0);
#endif
    return 0;
}

static void *place[5];
static jmp_buf library_place;
static void leave(void) { __builtin_longjmp(place, 1); }
static void leave_by_library(int n) { longjmp(library_place, n); }

int flow_jumps(void) {
    int kept = 7;
    volatile int steps = 0;
    if (__builtin_setjmp(place) == 0) { steps = steps + 1; leave(); return __LINE__; }
    CHECK(kept == 7 && steps == 1);
    int r = setjmp(library_place);
    if (r < 3) { steps = steps + 1; leave_by_library(r + 1); }
    CHECK(r == 3 && kept == 7 && steps == 4);
    return 0;
}
