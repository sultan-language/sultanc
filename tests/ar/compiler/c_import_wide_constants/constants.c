// Integer constants wider than 64 bits (C17 6.6, C23 6.4.4.2 and 6.7.3.3).
// Every value is the one GCC 13 or Clang 18 gives.
typedef __int128 i128;
typedef unsigned __int128 u128;
typedef _BitInt(100) b100;
typedef unsigned _BitInt(200) u200;
typedef _BitInt(200) i200;

#define ALL_BITS (~(u128)0)
#define WIDE_MACRO ((u128)1 << 100)
#define LEAST_MACRO ((i128)1 << 127)
#define NEGATIVE_MACRO (-((i128)5 << 70))

// ---- 65 to 128 bits ----
_Static_assert(ALL_BITS >> 120 == 255, "shift right, unsigned");
_Static_assert(((i128)-1 << 100) >> 100 == -1, "shift right, signed");
_Static_assert((((i128)3 << 70) ^ ((i128)1 << 71)) >> 70 == 1, "exclusive or");
_Static_assert(((i128)1 << 64) > 5, "greater");
_Static_assert((u128)-1 > 0xffffffffffffffffULL, "greater, unsigned");
_Static_assert((i128)(unsigned long long)-1 != -1, "extended by zeros");
_Static_assert(((u128)0xffffffffffffffffULL + 1) >> 64 == 1, "carry");
_Static_assert(((i128)1 << 100) / 1000003 % 251 == 74, "quotient");
_Static_assert(((i128)1 << 100) % 1000003 == 253109, "remainder");
_Static_assert((i128)-7 / 2 == -3 && (i128)-7 % 3 == -1, "toward zero");
_Static_assert(ALL_BITS / (((u128)1 << 65) + 3) == 0x7fffffffffffffffULL, "quotient of two words");
_Static_assert(!!((i128)1 << 100) && (((i128)1 << 100) ? 7 : 9) == 7, "condition");
_Static_assert((_Bool)((i128)1 << 100), "to _Bool");
_Static_assert((unsigned _BitInt(100))-1 + 1 == 0, "within its bits");
_Static_assert((b100)((i128)1 << 99) < 0, "sign of _BitInt(100)");

// ---- more than 128 bits ----
_Static_assert(((u200)1 << 180) >> 178 == 4, "shift");
_Static_assert(((i200)1 << 199) < 0, "sign");
_Static_assert((i200)-((i200)1 << 190) / ((i200)1 << 185) == -32, "quotient");
_Static_assert(340282366920938463463374607431768211456wb >> 128 == 1, "constant of 130 bits");

// ---- floating operands of casts ----
_Static_assert((int)1.5 == 1 && (int)-1.9 == -1 && (unsigned char)255.9 == 255, "truncated");
_Static_assert((int)(7 / 2.0 * 10) == 35 && (int)(float)16777217 == 16777216, "arithmetic");
_Static_assert((i128)1.5e30 > ((i128)1 << 100), "to 128 bits");

// ---- enumerators ----
enum small { SMALL_ONE = 1, SMALL_LAST = 0x7fffffff };
enum beyond_int { BEYOND = 0x100000000LL, BEYOND_ONE = 1 };
enum both_signs { MINUS = -1, ALL_ONES = 0xffffffffU };
enum unsigned_long { GREATEST = 0xffffffffffffffffULL };
enum of_128_bits { HUGE = (i128)1 << 100, AFTER_HUGE };
_Static_assert(sizeof(SMALL_LAST) == 4 && sizeof(enum small) == 4, "int");
_Static_assert(BEYOND >> 32 == 1 && sizeof(BEYOND_ONE) == 8, "a type of 64 bits");
_Static_assert(MINUS < ALL_ONES && sizeof(MINUS) == 8, "signed and wide");
_Static_assert(GREATEST > 0 && sizeof(enum unsigned_long) == 8, "unsigned");
_Static_assert(AFTER_HUGE - HUGE == 1 && HUGE >> 99 == 2 && sizeof(HUGE) == 16, "128 bits");

static int array_of_three[(int)(((i128)3 << 64) >> 64)];
constexpr u200 named = (u200)3 << 150;
_Static_assert(named >> 150 == 3, "named constant");

// ---- objects of static storage duration ----
static const u200 initial = (u200)5 << 170;
static const i128 initial_128 = -((i128)5 << 70);

int wide_objects(void) {
    if (initial >> 170 != 5) return __LINE__;
    if (initial_128 >> 70 != -5) return __LINE__;
    if (named >> 149 != 6) return __LINE__;
    if (HUGE >> 98 != 4) return __LINE__;
    if (sizeof array_of_three / sizeof array_of_three[0] != 3) return __LINE__;
    return 0;
}

// ---- switch ----
#define TOP ((u200)1 << 180)

static int of_200_bits(u200 value) {
    switch (value) {
    case TOP + 5: return 4;
    case 0: return 1;
    case TOP: return 3;
    case 7: return 2;
    default: return 9;
    }
}

static int signed_200_bits(i200 value) {
    int sum = 0;
    switch (value) {
    case -((i200)1 << 170): sum += 1;
    case -1: sum += 2; break;
    case 3 ... 6: sum = 10; break;
    case 9 ... 8: sum = 99; break;
    }
    return sum;
}

static int of_128_bits(i128 value) {
    switch (value) {
    case 0: return 1;
    case (i128)1 << 64: return 2;
    case (i128)1 << 100: return 3;
    case NEGATIVE_MACRO: return 4;
    }
    return 9;
}

// Labels inside a loop's body: the switch jumps into it.
static int into_a_loop(i128 value) {
    int count = 0, left = 2;
    switch (value) {
    case (i128)1 << 90: do { count += 1;
    case 5:                  count += 10;
                        } while (--left > 0);
    }
    return count;
}

int wide_switch(void) {
    if (of_200_bits(0) != 1 || of_200_bits(7) != 2) return __LINE__;
    if (of_200_bits(TOP) != 3 || of_200_bits(TOP + 5) != 4) return __LINE__;
    if (of_200_bits(TOP + 7) != 9) return __LINE__;
    if (signed_200_bits(-((i200)1 << 170)) != 3 || signed_200_bits(-1) != 2) return __LINE__;
    if (signed_200_bits(5) != 10 || signed_200_bits(8) != 0) return __LINE__;
    if (signed_200_bits(((i200)1 << 150) + 5) != 0) return __LINE__;
    if (of_128_bits(0) != 1 || of_128_bits((i128)1 << 64) != 2) return __LINE__;
    if (of_128_bits((i128)1 << 100) != 3 || of_128_bits(NEGATIVE_MACRO) != 4) return __LINE__;
    if (of_128_bits((i128)1 << 101) != 9) return __LINE__;
    if (into_a_loop((i128)1 << 90) != 22 || into_a_loop(5) != 21) return __LINE__;
    return 0;
}
