/* Loops whose vectors may do every iteration, against the same loops with a
   counter the compiler must read again at every step, which keeps them one
   element at a time: what is read after the loop, and what is written when the
   arrays are near each other. Returns 0, or the number of the loop that
   differs. */
#define SIZE 256
#define MIDDLE 96

typedef unsigned char byte;

static int ints[SIZE], expected_ints[SIZE];
static byte bytes[SIZE], expected_bytes[SIZE];
static double doubles[SIZE], expected_doubles[SIZE];

static void fill(void) {
    for (volatile int i = 0; i < SIZE; i++) {
        ints[i] = expected_ints[i] = i * 7919 - 1000;
        bytes[i] = expected_bytes[i] = (byte)(i * 37 + 11);
        doubles[i] = expected_doubles[i] = i * 0.75 - 9.0;
    }
}

static int same(void) {
    for (volatile int i = 0; i < SIZE; i++) {
        if (ints[i] != expected_ints[i]) return 0;
        if (bytes[i] != expected_bytes[i]) return 0;
        if (doubles[i] != expected_doubles[i]) return 0;
    }
    return 1;
}

/* ---- Values read after the loop ---- */
#define AFTER(name, qualifier)                                                               \
    static __attribute__((noinline)) int name##_index(int *a, int from, int n) {             \
        qualifier int i;                                                                     \
        for (i = from; i < n; i++) a[i] = a[i] * 3;                                          \
        return i;                                                                            \
    }                                                                                        \
    static __attribute__((noinline)) unsigned name##_sum(const int *a, int n, int *end) {    \
        unsigned total = 5;                                                                  \
        qualifier int i = 0;                                                                 \
        for (; i < n; i++) total += (unsigned)a[i];                                          \
        *end = i;                                                                            \
        return total;                                                                        \
    }                                                                                        \
    static __attribute__((noinline)) long name##_two(int *a, int n) {                        \
        qualifier int i = 0;                                                                 \
        for (; i < n; i++) a[i] += 1;                                                        \
        int first = i;                                                                       \
        for (; i < 2 * n; i++) a[i] -= 2;                                                    \
        return first * 1000L + i;                                                            \
    }

AFTER(vector, )
AFTER(single, volatile)

int check_after(int n) {
    fill();
    for (volatile int from = 0; from < 4; from++) {
        if (vector_index(ints, from, n) != single_index(expected_ints, from, n)) return 1;
    }
    int end = 0, expected_end = 0;
    unsigned total = vector_sum(ints, n, &end);
    if (total != single_sum(expected_ints, n, &expected_end) || end != expected_end) return 2;
    if (vector_two(ints, n) != single_two(expected_ints, n)) return 3;
    return same() ? 0 : 4;
}

/* ---- Arrays near each other ---- */
#define NEAR(name, type, qualifier)                                                          \
    static __attribute__((noinline)) void name##_copy(type *a, const type *b, int n) {       \
        for (qualifier int i = 0; i < n; i++) a[i] = (type)(b[i] + 1);                       \
    }                                                                                        \
    static __attribute__((noinline)) void name##_stores(type *a, type *b, int n) {           \
        for (qualifier int i = 0; i < n; i++) { a[i] = (type)(i & 63); b[i] = (type)(i & 31); } \
    }                                                                                        \
    static __attribute__((noinline)) void name##_then_read(type *a, const type *b, type *c, int n) { \
        for (qualifier int i = 0; i < n; i++) { a[i] = (type)(i & 63); c[i] = b[i]; }        \
    }                                                                                        \
    static __attribute__((noinline)) void name##_around(type *a, const type *b, int n) {     \
        for (qualifier int i = 1; i < n; i++) a[i] = (type)(b[i - 1] + b[i] - b[i + 1]);     \
    }                                                                                        \
    static __attribute__((noinline)) void name##_row(type *a, const type *b, int k, int n) { \
        for (qualifier int i = 0; i < n; i++) a[i] = (type)(a[i] + b[k]);                    \
    }

#define PAIR(type)              \
    NEAR(vector_##type, type, ) \
    NEAR(single_##type, type, volatile)

PAIR(int)
PAIR(byte)
PAIR(double)

#define CHECK(type, array, number)                                                           \
    fill();                                                                                  \
    vector_##type##_copy(array + MIDDLE, array + other, n);                                  \
    single_##type##_copy(expected_##array + MIDDLE, expected_##array + other, n);            \
    if (!same()) return number;                                                              \
    vector_##type##_stores(array + MIDDLE, array + other, n);                                \
    single_##type##_stores(expected_##array + MIDDLE, expected_##array + other, n);          \
    if (!same()) return number + 1;                                                          \
    fill();                                                                                  \
    vector_##type##_then_read(array + MIDDLE, array + other, array + 180, n);                \
    single_##type##_then_read(expected_##array + MIDDLE, expected_##array + other, expected_##array + 180, n); \
    if (!same()) return number + 2;                                                          \
    vector_##type##_around(array + MIDDLE, array + other, n);                                \
    single_##type##_around(expected_##array + MIDDLE, expected_##array + other, n);          \
    if (!same()) return number + 3;                                                          \
    fill();                                                                                  \
    vector_##type##_row(array + MIDDLE, array + other, 3, n);                                \
    single_##type##_row(expected_##array + MIDDLE, expected_##array + other, 3, n);          \
    if (!same()) return number + 4;

int check_near(int distance, int n) {
    int other = MIDDLE + distance;
    CHECK(int, ints, 10)
    CHECK(byte, bytes, 20)
    CHECK(double, doubles, 30)
    return 0;
}

// A count known when the loop is compiled: the vector loop does all of it, or
// leaves the rest. The same loops with a volatile index do one at a time.
#define FIXED(name, type, count, qualifier)                                 \
    type name##_sum_##type##_##count(const type *b, int skip) {             \
        type sum = 0;                                                       \
        if (skip) b += skip;                                                \
        for (qualifier int i = 0; i < count; i++) sum = (type)(sum + b[i]); \
        return sum;                                                         \
    }                                                                       \
    int name##_stores_##type##_##count(type *a, const type *b) {            \
        qualifier int k = 0;                                                \
        for (qualifier int i = 0; i < count; i++) a[i] = (type)(b[i] + 3);  \
        do { a[k + count] = (type)(a[k] * 2); } while (++k < count);        \
        return k;                                                           \
    }

#define FIXED_PAIR(type, count) FIXED(vector, type, count, ) FIXED(single, type, count, volatile)
#define FIXED_COUNTS(type)                                      \
    FIXED_PAIR(type, 1) FIXED_PAIR(type, 4) FIXED_PAIR(type, 8) \
    FIXED_PAIR(type, 16) FIXED_PAIR(type, 17) FIXED_PAIR(type, 64)

FIXED_COUNTS(int)
FIXED_COUNTS(byte)
FIXED_COUNTS(double)

#define CHECK_FIXED(type, array, count)                                                                              \
    fill();                                                                                                          \
    if (vector_sum_##type##_##count(array, 5) != single_sum_##type##_##count(expected_##array, 5)) return count;     \
    if (vector_stores_##type##_##count(array, array + 150) != count) return count;                                   \
    if (single_stores_##type##_##count(expected_##array, expected_##array + 150) != count || !same()) return count;

#define CHECK_COUNTS(type, array)                                                       \
    CHECK_FIXED(type, array, 1) CHECK_FIXED(type, array, 4) CHECK_FIXED(type, array, 8) \
    CHECK_FIXED(type, array, 16) CHECK_FIXED(type, array, 17) CHECK_FIXED(type, array, 64)

int check_fixed(void) {
    CHECK_COUNTS(int, ints)
    CHECK_COUNTS(byte, bytes)
    CHECK_COUNTS(double, doubles)
    return 0;
}
