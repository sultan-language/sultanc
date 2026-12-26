#include "c_long_double_records.h"
static struct one one_1 = { 1.25L }, one_2 = { 9.0L };
static struct two two_1 = { 1.25L, 2 }, two_2 = { 3, 4 };
static struct first first_1 = { 1.25L, 2 }, first_2 = { 3, 4 };
static struct last last_1 = { 2, 1.25L }, last_2 = { 3, 4 };
static struct mixed mixed_1 = { 2, 1.25L }, mixed_2 = { 3, 4 };
static struct array array_1 = { { 1.25L, 2 } }, array_2 = { { 3, 4 } };
static struct inner inner_1 = { { 1.25L } }, inner_2 = { { 3 } };
static struct four four_1 = { 1.25L, 2, 3, 4 }, four_2 = { 5, 6, 7, 8 };
static struct five five_1 = { { 1.25L, 2, 3, 4, 5 } }, five_2 = { { 5, 6, 7, 8, 9 } };
#define CHECK(T, SUM) \
    static int check_##T(void) { \
        struct T (*volatile at)(int, struct T, L, struct T, double) = pass_##T; \
        int k = (int)(sum_##T(T##_1) + 0.75L); \
        L want = sum_##T(T##_2); \
        return sum_##T(pass_##T(k, T##_1, -1.0L, T##_2, 0.25)) == sum_##T(T##_1) \
            && sum_##T(pass_##T(k, T##_1, 0.5L, T##_2, 0.25)) == want \
            && sum_##T(at(k, T##_1, 0.5L, T##_2, 0.25)) == want; }
EACH(CHECK)
#define RUN(T, SUM) place++; if (!check_##T()) return place;
int long_double_records(void) {
    int place = 0;
    EACH(RUN)
    union either v = { 1.25L }, w = { 9 };
    if (pass_either(2, v, 0.5L, w, 0.25).a != 9) return 20;
    L (*volatile at)(L, int, L, double, L) = scalar;
    if (scalar(1.5L, 2, 3, 0.5, 4) != 0.5L || at(1.5L, 2, 3, 0.5, 4) != 0.5L) return 21;
    return 0;
}
