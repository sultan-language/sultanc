/* Each loop against the same loop with a counter the compiler must read again
   at every step, which keeps it one element at a time. Returns 0, or the
   number of the loop that differs. */
#define SIZE 96
#define GAP 8

typedef unsigned char byte;

static int ints[SIZE + GAP], other_ints[SIZE + GAP], expected_ints[SIZE + GAP];
static byte bytes[SIZE + GAP], other_bytes[SIZE + GAP], expected_bytes[SIZE + GAP];
static short shorts[SIZE + GAP], other_shorts[SIZE + GAP], expected_shorts[SIZE + GAP];
static float floats[SIZE + GAP], other_floats[SIZE + GAP], expected_floats[SIZE + GAP];

#define LOOP(name, counter, type, from, compare, statement)                                   \
    static __attribute__((noinline)) void name(type *a, const type *b, counter n) {           \
        for (counter i = from; i compare n; i++) statement;                                   \
    }                                                                                         \
    static __attribute__((noinline)) void name##_single(type *a, const type *b, counter n) {  \
        for (volatile counter i = from; i compare n; i++) statement;                          \
    }

LOOP(add_int, int, int, 0, <, a[i] = a[i] + b[i] * 3)
LOOP(from_two, int, int, 2, <=, a[i] = b[i] - a[i])
LOOP(until_equal, int, int, 0, !=, a[i] = a[i] ^ b[i])
LOOP(unsigned_counter, unsigned, int, 1, <, a[i] = b[i] > a[i] ? b[i] : a[i])
LOOP(index_as_value, int, int, 0, <, a[i] = b[i] + i)
LOOP(long_counter, long, byte, 0, <, a[i] = (byte)(b[i] * 5 + a[i]))
LOOP(byte_limit, int, byte, 0, <, a[i] = a[i] > b[i] ? a[i] : b[i])
/* What is computed as `int` and kept as a byte or a `short`. */
LOOP(average, int, byte, 0, <, a[i] = (byte)((a[i] + b[i] + 1) >> 1))
LOOP(blend, int, byte, 0, <, a[i] = (byte)((a[i] * 77 + b[i] * (256 - 77)) >> 8))
LOOP(scaled, int, short, 0, <, a[i] = (short)(a[i] < 0 ? b[i] * 7 : a[i] - b[i] * 24))
LOOP(half, int, float, 0, <, a[i] = b[i] * 0.5f + a[i])

/* Counters kept in fewer bits than an `int`. */
LOOP(short_counter, short, int, 0, <, a[i] = b[i] + 3)
LOOP(unsigned_short_counter, unsigned short, float, 0, <, a[i] = b[i] * 2.0f)
LOOP(byte_counter, byte, int, 0, <, a[i] = b[i] + n)
/* Indexes that are a counter plus what the loop does not change. */
LOOP(index_from_zero, long, int, 4, <, a[i - 4] = b[i] + 1)
LOOP(index_and_length, int, int, 0, <, a[n - 1 + i - n + 1] = b[i + (n & 3)])
LOOP(cut_index, long, int, 1, <, a[(int)i - 1] = b[(int)i + 1] ^ 1)
LOOP(two_counters, int, int, 0, <, { short j = (short)(i + 2); a[i] = b[j]; })
/* The same array at two places; a value read from one place again and again,
   which the loop may write. */
LOOP(later_part, int, int, 0, <, a[i + n] = a[i])
LOOP(one_element, int, int, 0, <, a[i] = b[i] + b[7])
LOOP(own_element, int, int, 0, <, a[i] = b[i] + a[9])

/* A row of a matrix added to another, as in a product of matrices. */
static __attribute__((noinline)) void product(float *c, const float *a, const float *b, int n) {
    for (int i = 0; i < n; i++)
        for (int k = 0; k < n; k++)
            for (int j = 0; j < n; j++) c[i * n + j] += a[i * n + k] * b[k * n + j];
}
static __attribute__((noinline)) void product_single(float *c, const float *a, const float *b, int n) {
    for (int i = 0; i < n; i++)
        for (int k = 0; k < n; k++)
            for (volatile int j = 0; j < n; j++) c[i * n + j] += a[i * n + k] * b[k * n + j];
}

/* The elements written are the ones read later: only one at a time is right. */
LOOP(next_from_this, int, int, 0, <, a[i + 1] = a[i] + 1)

static __attribute__((noinline)) unsigned sum(const byte *a, int n) {
    unsigned total = 0;
    for (int i = 0; i < n; i++) total += a[i];
    return total;
}
static __attribute__((noinline)) int count(const int *a, const int *b, int n) {
    int found = 0;
    for (int i = 0; i < n; i++) if (a[i] > b[i]) found++;
    return found;
}

static void fill(void) {
    for (volatile int i = 0; i < SIZE + GAP; i++) {
        ints[i] = expected_ints[i] = i * 7919 % 1000 - 500;
        other_ints[i] = i * 104729 % 1000 - 500;
        bytes[i] = expected_bytes[i] = (byte)(i * 37);
        other_bytes[i] = (byte)(i * 91 + 5);
        shorts[i] = expected_shorts[i] = (short)(i * 7919 - 30000);
        other_shorts[i] = (short)(i * 3571);
        floats[i] = expected_floats[i] = (float)i * 0.25f;
        other_floats[i] = (float)(i % 9) - 3.5f;
    }
}
static int same(const void *a, const void *b, int size) {
    const volatile byte *left = a, *right = b;
    for (int i = 0; i < size; i++) if (left[i] != right[i]) return 0;
    return 1;
}

#define CHECK(number, name, a, b, expected)                      \
    fill();                                                      \
    name(a, b, n);                                               \
    name##_single(expected, b, n);                               \
    if (!same(a, expected, sizeof a)) return number;

int check_length(int n) {
    CHECK(1, add_int, ints, other_ints, expected_ints)
    CHECK(2, from_two, ints, other_ints, expected_ints)
    CHECK(3, until_equal, ints, other_ints, expected_ints)
    CHECK(4, unsigned_counter, ints, other_ints, expected_ints)
    CHECK(5, index_as_value, ints, other_ints, expected_ints)
    CHECK(6, long_counter, bytes, other_bytes, expected_bytes)
    CHECK(7, byte_limit, bytes, other_bytes, expected_bytes)
    CHECK(8, next_from_this, ints, other_ints, expected_ints)
    CHECK(11, average, bytes, other_bytes, expected_bytes)
    CHECK(12, blend, bytes, other_bytes, expected_bytes)
    CHECK(13, scaled, shorts, other_shorts, expected_shorts)
    CHECK(14, short_counter, ints, other_ints, expected_ints)
    CHECK(15, unsigned_short_counter, floats, other_floats, expected_floats)
    CHECK(16, byte_counter, ints, other_ints, expected_ints)
    CHECK(17, index_from_zero, ints, other_ints, expected_ints)
    CHECK(18, index_and_length, ints, other_ints, expected_ints)
    CHECK(19, cut_index, ints, other_ints, expected_ints)
    CHECK(21, two_counters, ints, other_ints, expected_ints)
    if (n < SIZE / 2) {
        CHECK(22, later_part, ints, other_ints, expected_ints)
    }
    CHECK(23, one_element, ints, other_ints, expected_ints)
    CHECK(24, own_element, ints, other_ints, expected_ints)
    if (n <= 10) {
        fill();
        product(floats, other_floats, other_floats, n);
        product_single(expected_floats, other_floats, other_floats, n);
        if (!same(floats, expected_floats, sizeof floats)) return 25;
    }
    fill();
    half(floats, floats, n);
    half_single(expected_floats, expected_floats, n);
    if (!same(floats, expected_floats, sizeof floats)) return 9;
    fill();
    unsigned total = 0;
    int found = 0;
    for (volatile int i = 0; i < n; i++) {
        total += bytes[i];
        found += ints[i] > other_ints[i];
    }
    if (sum(bytes, n) != total || count(ints, other_ints, n) != found) return 10;
    return 0;
}

/* The source and the target in the same memory, one a few elements after the other. */
int check_overlap(int distance) {
    fill();
    add_int(ints + distance, ints, SIZE);
    add_int_single(expected_ints + distance, expected_ints, SIZE);
    if (!same(ints, expected_ints, sizeof ints)) return 1;
    fill();
    add_int(ints, ints + distance, SIZE);
    add_int_single(expected_ints, expected_ints + distance, SIZE);
    if (!same(ints, expected_ints, sizeof ints)) return 2;
    /* The value read again and again is one of those written. */
    fill();
    one_element(ints + distance, ints, SIZE);
    one_element_single(expected_ints + distance, expected_ints, SIZE);
    if (!same(ints, expected_ints, sizeof ints)) return 3;
    return 0;
}
