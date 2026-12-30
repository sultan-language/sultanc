/* Operands of `asm` in MMX registers (`y`) and in any register of the x87
   (`f`), which the text finds by its place on the stack. Each function
   returns 0, or the line that failed. */
#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)

#if defined(__x86_64__)
static int low(int a) { int r; __asm__("movq %1, %0" : "=y"(r) : "y"(a)); __asm__("emms"); return r; }
static long long whole(long long a) { long long r; __asm__("movq %1, %0" : "=y"(r) : "y"(a)); __asm__("emms"); return r; }
static long long sum(long long a, long long b) { __asm__("paddw %1, %0" : "+y"(a) : "y"(b)); __asm__("emms"); return a; }
static double times(double a, double b) { double r; __asm__("fmul %1" : "=t"(r) : "f"(b), "0"(a)); return r; }
static double root(double a) { double r; __asm__("fld %1; fsqrt" : "=&t"(r) : "f"(a)); return r; }
static double both(double a, double b, double c) {
    double r;
    __asm__("fmul %3; fadd %2" : "=t"(r) : "0"(a), "f"(b), "f"(c));
    return r;
}
static long double mixed(int a, float b, long double c) {
    long double r;
    __asm__("fsub %2; fadds %3" : "=t"(r) : "0"((long double)a), "f"(c), "m"(b));
    return r;
}
#endif

int mmx_registers(void) {
#if defined(__x86_64__)
    CHECK(low(-7) == -7);
    CHECK(whole(-70000000001LL) == -70000000001LL);
    CHECK(sum(0x0001000200030004LL, 0x0001ffff00010001LL) == 0x0002000100040005LL);
#endif
    return 0;
}

int x87_registers(void) {
#if defined(__x86_64__)
    CHECK(times(3, 4) == 12);
    CHECK(root(9) == 3);
    CHECK(both(2, 3, 4) == 11);
    CHECK(mixed(7, 0.5f, 4) == 3.5L);
#endif
    return 0;
}
