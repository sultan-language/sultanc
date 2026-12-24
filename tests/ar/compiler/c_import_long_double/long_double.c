/* long double in the target's own format. */
#include <float.h>

#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)

struct sample { char tag; long double value; int after; };

static long double half(long double x) { return x / 2; }
static long double table[3] = { 0.5L, 1.25L, -3.0L };

/* The bytes of a value as its format says. */
int ld_format(void) {
#if LDBL_MANT_DIG == 64
    union { long double f; struct { unsigned long long m; unsigned short e; } p; } u;
    CHECK(sizeof(long double) == 16 && _Alignof(long double) == 16);
    u.f = 1.0L;
    CHECK(u.p.m == 0x8000000000000000ull && u.p.e == 0x3fff);
    u.f = 0.1L;
    CHECK(u.p.m == 0xcccccccccccccccdull && u.p.e == 0x3ffb);
    u.f = -LDBL_MAX;
    CHECK(u.p.m == ~0ull && u.p.e == 0xfffe);
    u.f = 3.64519953188247460253e-4951L;
    CHECK(u.p.m == 1 && u.p.e == 0);
#else
    CHECK(sizeof(long double) == sizeof(double) && LDBL_MANT_DIG == DBL_MANT_DIG);
#endif
    return 0;
}

int ld_arithmetic(int n) {
    long double a = n, b = 0.25L;
    CHECK(a + b == 3.25L && a - b == 2.75L && a * b == 0.75L && a / b == 12);
    CHECK(a > b && b < a && a >= 3 && a <= 3 && a != b && !(a == b));
    CHECK(-a == -3 && +b == 0.25L && !(a - a));
    a += 1; a *= 2; a -= b; a++; --a;
    CHECK(a == 7.75L);
#if LDBL_MANT_DIG == 64
    /* 2^63 + 1 has no double. */
    a = 9223372036854775807.0L;
    CHECK(a + 1 == 9223372036854775808.0L && a + 2 - 9223372036854775808.0L == 1);
    CHECK((double)(1 + LDBL_EPSILON) == 1.0);
#endif
    CHECK(a / 0.0L > LDBL_MAX && (a - a) / 0.0L != (a - a) / 0.0L);
    return 0;
}

int ld_convert(int n) {
    long double a = n;
    double d = a / 2;
    float f = (float)(a / 4);
    CHECK(d == 3.5 && f == 1.75f && (int)(a / 2) == 3 && (long)-(a / 2) == -3);
    CHECK((long double)d + f == 5.25L);
    unsigned long long big = 1ull << 63;
    CHECK((unsigned long long)(long double)big == big);
    n *= 1.5L;
    CHECK(n == 10);
    _Bool some = a;
    CHECK(some == 1 && (a ? 1 : 0));
    return 0;
}

int ld_storage(int n) {
    struct sample s[2];
    s[1].value = table[n];
    s[1].after = 9;
    s[0] = s[1];
    long double *p = &s[0].value;
    *p *= 2;
    CHECK(s[0].value == -6 && s[1].value == -3 && s[0].after == 9);
    CHECK(half(*p) == -3 && half(half(8)) == 2);
    table[1] += table[0];
    CHECK(table[1] == 1.75L);
    return 0;
}
