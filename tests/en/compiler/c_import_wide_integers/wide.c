/* `_BitInt` wider than 128 bits (C23 6.2.5p5). Each function returns 0, or
   the line that failed. */
#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)
typedef unsigned _BitInt(256) u256;
typedef _BitInt(200) s200;

static u256 power(u256 base, unsigned n) { u256 r = 1; while (n--) r *= base; return r; }

int wide_arithmetic(void) {
    u256 big = power(10, 60);
    CHECK(sizeof(u256) == 32);
    CHECK(big / power(10, 58) == 100 && big % 7 == 1);
    CHECK((unsigned long long)(big >> 60) == (unsigned long long)(power(5, 60)));
    CHECK((u256)0 - 1 == ~(u256)0 && (u256)(~(u256)0 + 1) == 0);
    CHECK(((u256)1 << 255) >> 254 == 2);
    CHECK((big ^ big) == 0 && (big | 1) != big && (big & 1) == 0);
    u256 n = big;
    n++;
    CHECK(n > big && n - big == 1 && --n == big);
    return 0;
}

int wide_signed(void) {
    s200 a = -5, b = 3;
    CHECK(a < b && a * b == -15 && a / b == -1 && a % b == -2);
    CHECK(a >> 1 == -3 && -a == 5);
    s200 c = (s200)1 << 150;
    CHECK(-c < a && c > b && (-c) / c == -1);
    CHECK((long long)a == -5 && (double)c == 0x1p150);
    s200 d = (s200)0x1p140;
    CHECK(d >> 139 == 2);
    unsigned long long x = 7;
    CHECK((s200)x + a == 2);
    return 0;
}
