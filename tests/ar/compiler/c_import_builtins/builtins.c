/* The builtins C libraries use. */
#include <limits.h>
#include <math.h>

#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)
#define SAME_TYPE(v, t) (__extension__ ({ \
    _Static_assert(__builtin_types_compatible_p(__typeof__(v), t), "another type"); 1; }))

_Static_assert(__builtin_choose_expr(1, 3, "text") == 3, "choose");
_Static_assert(__builtin_constant_p(4) && __builtin_expect(1, 0), "constant");
_Static_assert(__builtin_clz(1) == 31 && __builtin_clzll(1) == 63 && __builtin_ctzll(8) == 3, "zeros");
_Static_assert(__builtin_popcountll(~0ull) == 64 && __builtin_popcount(-1) == 32, "ones");
_Static_assert(__builtin_bswap16(0x1234) == 0x3412 && __builtin_bswap32(0x12345678) == 0x78563412, "bytes");

enum { SHIFT = __builtin_ctz(16) };
static int table[__builtin_popcount(7)];
static const double special[] = { INFINITY, NAN, HUGE_VAL };

int bit_builtins(int n) {
    unsigned u = n;
    unsigned long long w = (unsigned long long)n << 40;
    CHECK(__builtin_clz(u) == 28 && __builtin_ctz(u) == 3 && __builtin_ffs(n) == 4 && __builtin_ffs(n - 8) == 0);
    CHECK(__builtin_clzll(w) == 20 && __builtin_ctzll(w) == 43 && __builtin_ffsll(w) == 44);
    CHECK(__builtin_popcount(u - 1) == 3 && __builtin_parity(u - 1) == 1 && __builtin_popcountll(w - 1) == 43);
    CHECK(__builtin_bswap16(u) == 0x800 && __builtin_bswap32(u) == 0x8000000 && __builtin_bswap64(w) == 0x80000);
    return 0;
}

int overflow_builtins(int one) {
    int r;
    unsigned u;
    long long w;
    unsigned char c;
    CHECK(__builtin_add_overflow(INT_MAX, one, &r) && r == INT_MIN);
    CHECK(!__builtin_sub_overflow(one, 3, &r) && r == -2);
    CHECK(__builtin_mul_overflow(LLONG_MAX, one + 1, &w) && w == -2);
    CHECK(__builtin_sub_overflow(one, 2, &u) && u == UINT_MAX);
    CHECK(__builtin_add_overflow(200, 55 + one, &c) && c == 0);
    CHECK(!__builtin_add_overflow(-one, UINT_MAX, &u) && u == UINT_MAX - 1);
    CHECK(__builtin_smul_overflow(INT_MIN, -one, &r) && !__builtin_uadd_overflow(1, one, &u) && u == 2);
    return 0;
}

int atomic_builtins(void) {
    int v = 5, e = 5, out;
    unsigned char b = 250;
    long long w = 1;
    CHECK(__atomic_fetch_add(&v, 3, __ATOMIC_SEQ_CST) == 5 && __atomic_load_n(&v, __ATOMIC_ACQUIRE) == 8);
    CHECK(!__atomic_compare_exchange_n(&v, &e, 1, 0, __ATOMIC_ACQ_REL, __ATOMIC_RELAXED) && e == 8);
    CHECK(__atomic_compare_exchange_n(&v, &e, 1, 0, __ATOMIC_ACQ_REL, __ATOMIC_RELAXED) && v == 1);
    CHECK(__atomic_add_fetch(&b, 10, __ATOMIC_RELAXED) == 4 && __atomic_or_fetch(&b, 8, __ATOMIC_RELAXED) == 12);
    CHECK(__atomic_exchange_n(&w, 7, __ATOMIC_SEQ_CST) == 1 && __atomic_nand_fetch(&w, 3, __ATOMIC_SEQ_CST) == -4);
    __atomic_store_n(&v, 20, __ATOMIC_RELEASE);
    __atomic_load(&v, &out, __ATOMIC_ACQUIRE);
    CHECK(out == 20 && __sync_val_compare_and_swap(&v, 20, 30) == 20 && __sync_bool_compare_and_swap(&v, 30, 40));
    CHECK(__sync_fetch_and_sub(&v, 1) == 40 && __sync_lock_test_and_set(&v, 1) == 39);
    __sync_lock_release(&v);
    __sync_synchronize();
    CHECK(v == 0);
    return 0;
}

int float_builtins(double two) {
    double nan = __builtin_nan(""), inf = __builtin_inf();
    CHECK(__builtin_isnan(nan) && !__builtin_isnan(two) && __builtin_isinf(-inf) && __builtin_isinf_sign(-inf) == -1);
    CHECK(__builtin_isfinite(two) && !__builtin_isfinite(inf) && __builtin_isnormal(two) && !__builtin_isnormal(1e-310));
    CHECK(__builtin_signbit(-0.0) && !__builtin_signbit(two) && __builtin_fabs(-two) == 2 && __builtin_copysign(two, -1.0) == -2);
    CHECK(__builtin_isunordered(nan, two) && !__builtin_isless(nan, two) && __builtin_isgreater(two, 1.0));
    CHECK(special[0] == inf && special[1] != special[1] && special[2] == inf && __builtin_huge_valf() == __builtin_inff());
    return 0;
}

int memory_builtins(void) {
    char text[16];
    __builtin_memset(text, 0, sizeof text);
    __builtin_strcpy(text, "sultan");
    __builtin_memcpy(text + 6, "c", 2);
    CHECK(__builtin_strlen(text) == 7 && __builtin_strcmp(text, "sultanc") == 0 && __builtin_memcmp(text, "sul", 3) == 0);
    char *a = __builtin_alloca(9), *b = __builtin_alloca(9);
    a[8] = 1;
    b[8] = 2;
    CHECK(a != b && a[8] == 1 && b[8] == 2);
    return 0;
}

int constant_builtins(int n) {
    const char *text = "x";
    const char **slot = &text;
    CHECK(SHIFT == 4 && sizeof table == 3 * sizeof(int));
    CHECK(SAME_TYPE(text, const char *) && SAME_TYPE(*slot, const char *) && SAME_TYPE(n, int));
    CHECK(!__builtin_types_compatible_p(__typeof__(text), char *) && __builtin_types_compatible_p(const int, int));
    __extension__ int copy = n;
    CHECK(__builtin_expect(copy == 3, 1) && sizeof(__builtin_choose_expr(1, (char)1, 2.0)) == 1);
    if (n == 99) __builtin_unreachable();
    return 0;
}
