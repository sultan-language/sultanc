/* `a * b + c` of one expression is rounded once where the function's processor
   has the instruction, and `#pragma STDC FP_CONTRACT` turns that off and on.
   Each function returns 0, or the line that failed. */
#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)
#if defined(__x86_64__)
#define FUSED __attribute__((target("fma"), noinline))
#else
#define FUSED __attribute__((noinline))
#endif

typedef double pair __attribute__((vector_size(16)));

/* 0.1 is a little more than a tenth: ten of it are one and REST, and REST is
   lost when the product is rounded first. */
static volatile double tenth = 0.1, ten = 10.0, one = 1.0;
#define REST 0x1p-54

/* Whether this processor has the instruction the functions below use. */
int processor_fuses(void) {
#if defined(__x86_64__)
    return __builtin_cpu_supports("fma") != 0;
#elif defined(__aarch64__) || (defined(__riscv) && __riscv_xlen == 64)
    return 1;
#else
    return 0;
#endif
}

FUSED int one_expression(void) {
    double a = tenth, b = ten, c = one, sum;
    pair v = { a, 2 * a }, w = { b, b }, x = { -c, -2 * c }, r;
    float f = 0.1f, g = 10.0f, h = 1.0f;
    CHECK(a * b - c == REST);
    CHECK(-c + a * b == REST);
    CHECK(c - a * b == -REST);
    CHECK(-(a * b) + c == -REST);
    CHECK((c, a * b) - c == REST);
    CHECK((1 ? a * b : c) - c == REST);
    sum = -c;
    sum += a * b;
    CHECK(sum == REST);
    sum = c;
    sum -= a * b;
    CHECK(sum == -REST);
    r = v * w + x;
    CHECK(r[0] == REST && r[1] == 2 * REST);
    r = x + v * w;
    CHECK(r[0] == REST && r[1] == 2 * REST);
    CHECK(f * g - h == 0x1p-26f);
    /* The product on the left is the one taken in. */
    CHECK(a * b - b * a == REST);
    return 0;
}

FUSED int other_expressions(void) {
    double a = tenth, b = ten, c = one, product = a * b;
    const double k = 0.1;
    CHECK(product - c == 0);
    CHECK(({ a * b; }) - c == 0);
    CHECK(-(-(a * b)) - c == 0);
    CHECK((double)(float)(a * b) - c == 0);
    /* Two constants have no product to take in. */
    CHECK(k * 10.0 - c == 0);
    return 0;
}

FUSED int pragma_in_a_block(void) {
#pragma STDC FP_CONTRACT OFF
    double a = tenth, b = ten, c = one;
    CHECK(a * b - c == 0);
    {
#pragma clang fp contract(on)
        CHECK(a * b - c == REST);
    }
    CHECK(a * b - c == 0);
    return 0;
}

#pragma STDC FP_CONTRACT OFF
FUSED int pragma_in_the_file(void) {
    double a = tenth, b = ten, c = one;
    CHECK(a * b - c == 0);
    return 0;
}
#pragma STDC FP_CONTRACT DEFAULT

/* An x86-64 function without the `fma` feature rounds twice. */
int without_the_feature(void) {
#if defined(__x86_64__) && !defined(__FMA__)
    double a = tenth, b = ten, c = one;
    CHECK(a * b - c == 0);
#endif
    return 0;
}
