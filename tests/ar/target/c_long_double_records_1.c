#include "c_long_double_records.h"
#define DEFINE(T, SUM) \
    L sum_##T(struct T v) { return SUM; } \
    struct T pass_##T(int k, struct T v, L x, struct T w, double d) { \
        return sum_##T(v) + x + d == k ? w : v; }
EACH(DEFINE)
union either pass_either(int k, union either v, L x, union either w, double d) { return v.a + x + d == k ? w : v; }
L scalar(L x, int k, L y, double d, L z) { return x * k + y * d - z; }
