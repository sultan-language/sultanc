#include "shapes_ar.h"
#include "shapes_ar.h"

int main(void) {
    نقطة p = { 1, 2 };
    عقدة last = { 0, { 5, 0 }, 1 };
    عقدة first = { &last, { 7, 0 }, 2 };
    رسالة w = { 3, 40 };
    سطر l = { { 1, 2, 3, 4 }, 0 };
    زوج_int32_t g = { 1, 2 };
    size s = { 6, 7 };
    struct edge e = { 1 };
    union word u = { 1 };
    حال k = حال_مغلق;
    لون c = لون_أزرق;
    p = النقطة_التالية(p);
    if (p.س != 2 || p.ص != 3) return 1;
    if (مجموع_العقد(&first) != 12) return 2;
    tuple_int32_t_double r = خليط(w, &l, 2.5, &k, &c, g);
    if (r._0 != 1142 || r._1 != 6.5) return 3;
    if (مساحة(s, &e, &u, 0, stdout) != 42) return 4;
    if (sizeof(رسالة) != 5 || sizeof(لون) != 1 || sizeof(سطر) != 64) return 5;
    if (طول_العبارة(0, 9) != 9) return 6;
    return (int)الجواب();
}
