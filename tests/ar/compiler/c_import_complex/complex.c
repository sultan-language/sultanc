/* C complex numbers (C17 6.2.5p11, annex G). Each function returns 0, or
   the line that failed. */
#include <complex.h>
#ifndef CMPLX
#define CMPLX(x, y) __builtin_complex((double)(x), (double)(y))
#endif
#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)

struct wave { double _Complex a; float _Complex b; };

static double _Complex rotate(double _Complex z) { return z * I; }
static float _Complex pair(float a, float b) { return a + b * _Complex_I; }

int complex_arithmetic(void) {
    double _Complex z = 3.0 + 4.0 * I, w = 1.0 - 2.0 * I;
    CHECK(creal(z) == 3.0 && cimag(z) == 4.0);
    CHECK(z + w == 4.0 + 2.0 * I && z - w == 2.0 + 6.0 * I);
    CHECK(z * w == 11.0 - 2.0 * I);
    CHECK(z / w == -1.0 + 2.0 * I);
    CHECK(~z == 3.0 - 4.0 * I && -z == -3.0 - 4.0 * I);
    CHECK(rotate(z) == -4.0 + 3.0 * I);
    z += 1;
    CHECK(__real__ z == 4.0 && __imag__ z == 4.0);
    __imag__ z = 0;
    CHECK(z == 4.0 && z != w && !(z == w));
    CHECK(z ? 1 : 0);
    CHECK((double)z == 4.0 && (_Bool)(0.0 + 1.0 * I));
    return 0;
}

int complex_objects(void) {
    static double _Complex table[2] = { 1.0, 2.0 + 3.0 * I };
    struct wave s = { 1.0 + 2.0 * I, pair(5, 6) }, t = s;
    __real__ t.a = 9;
    CHECK(creal(s.a) == 1.0 && creal(t.a) == 9.0 && cimagf(t.b) == 6.0f);
    CHECK(table[1] == 2.0 + 3.0 * I && cimag(table[0]) == 0.0);
    CHECK(sizeof(double _Complex) == 16 && sizeof(float _Complex) == 8);
    int _Complex n = 3 + 4i;
    n = n * n;
    CHECK(__real__ n == -7 && __imag__ n == 24);
    return 0;
}

int complex_library(void) {
    long double _Complex wide = 1.0L + 2.0L * _Complex_I;
    CHECK(conjl(wide) == ~wide && cimagl(conjl(wide)) == -2.0L);   /* returned in two x87 registers on x86-64 */
    CHECK(cabs(3.0 + 4.0 * I) == 5.0);
    CHECK(cabsf(pair(3, 4)) == 5.0f);
    double _Complex r = csqrt(-4.0);
    CHECK(creal(r) == 0.0 && cimag(r) == 2.0);
    CHECK(conj(1.0 + 2.0 * I) == 1.0 - 2.0 * I);
    CHECK(CMPLX(1.0, 2.0) == 1.0 + 2.0 * I);
    return 0;
}
