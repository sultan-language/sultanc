/* GCC vector types (GCC manual, "Vector Extensions"). Each function returns
   0, or the line that failed. */
#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)

typedef int int4 __attribute__((vector_size(16)));
typedef float float4 __attribute__((vector_size(16)));
typedef unsigned char byte16 __attribute__((vector_size(16)));
typedef long long long4 __attribute__((vector_size(32)));
typedef short short8 __attribute__((vector_size(16)));

struct particle { float4 position; int4 cell; char mark; };

static int4 make(int a, int b, int c, int d) { return (int4){ a, b, c, d }; }
static float4 scale(float4 v, float s) { return v * s; }

int vector_arithmetic(void) {
    int4 a = { 1, 2, 3, 4 }, b = make(10, 20, 30, 40);
    int4 c = a + b * 2 - 1;
    CHECK(sizeof(int4) == 16 && _Alignof(int4) == 16);
    CHECK(c[0] == 20 && c[1] == 41 && c[2] == 62 && c[3] == 83);
    c <<= a;
    CHECK(c[0] == 40 && c[3] == 83 << 4);
    c = -a;
    CHECK(c[2] == -3 && (~a)[1] == -3);
    c = b / a % 7;
    CHECK(c[0] == 3 && c[3] == 3);
    float4 f = scale((float4){ 1, 2, 3, 4 }, 0.5f);
    CHECK(f[0] == 0.5f && f[3] == 2.0f);
    byte16 m = { 250, 1 };
    m += 10;
    CHECK(m[0] == 4 && m[1] == 11 && m[15] == 10);
    return 0;
}

int vector_comparison(void) {
    int4 a = { 1, 5, 3, 7 }, b = { 4, 4, 4, 4 };
    int4 less = a < b;
    CHECK(less[0] == -1 && less[1] == 0 && less[2] == -1 && less[3] == 0);
    int4 smaller = (a & less) | (b & ~less);
    CHECK(smaller[0] == 1 && smaller[1] == 4 && smaller[3] == 4);
    float4 x = { 1, 2, 3, 4 }, y = { 1, 0, 3, 0 };
    int4 same = x == y;
    CHECK(same[0] == -1 && same[1] == 0 && same[2] == -1);
    return 0;
}

int vector_lanes(void) {
    int4 a = { 1, 2, 3, 4 }, b = { 5, 6, 7, 8 };
    int4 s = __builtin_shuffle(a, b, (int4){ 0, 4, 1, 5 });
    CHECK(s[0] == 1 && s[1] == 5 && s[2] == 2 && s[3] == 6);
    s = __builtin_shufflevector(a, b, 7, 0, 3, 4);
    CHECK(s[0] == 8 && s[1] == 1 && s[2] == 4 && s[3] == 5);
    float4 f = __builtin_convertvector(a, float4);
    CHECK(f[0] == 1.0f && f[3] == 4.0f);
    byte16 bytes = (byte16)a;
    CHECK(bytes[0] == 1 && bytes[4] == 2 && bytes[1] == 0);
    int i, sum = 0;
    for (i = 0; i < 4; i++) { a[i] *= 3; sum += a[i]; }
    CHECK(sum == 30);
    CHECK(__builtin_reduce_add(a) == 30 && __builtin_reduce_max(a) == 12);
    s = __builtin_elementwise_min(a, b);
    CHECK(s[0] == 3 && s[1] == 6 && s[2] == 7 && s[3] == 8);
    return 0;
}

int vector_storage(void) {
    static short8 table[2] = { { 1, 2, 3 }, { 9, 8, 7, 6, 5, 4, 3, 2 } };
    struct particle p = { { 1, 2, 3, 4 }, { 5 }, 'x' };
    struct particle q = p;
    q.position[1] = 7;
    CHECK(p.position[1] == 2 && q.position[1] == 7 && q.cell[0] == 5 && q.cell[3] == 0 && q.mark == 'x');
    CHECK(table[0][2] == 3 && table[0][3] == 0 && table[1][7] == 2);
    long4 w = { 1, -2, 3, -4 };
    long4 *at = &w;
    *at = *at * w;
    CHECK(w[1] == 4 && w[3] == 16 && sizeof w == 32);
    return 0;
}
