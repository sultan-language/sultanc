#include "shapes.h"
#include "shapes.h"

int main(void) {
    Point p = { 1, 2 };
    Node last = { 0, { 5, 0 }, 1 };
    Node first = { &last, { 7, 0 }, 2 };
    Wire w = { 3, 40 };
    Line l = { { 1, 2, 3, 4 }, 0 };
    Pair_int32_t g = { 1, 2 };
    size s = { 6, 7 };
    struct edge e = { 1 };
    union word u = { 1 };
    Kind k = Kind_closed;
    Color c = Color_blue;
    p = point_next(p);
    if (p.x != 2 || p.y != 3) return 1;
    if (node_sum(&first) != 12) return 2;
    tuple_int32_t_double r = mix(w, &l, 2.5, &k, &c, g);
    if (r._0 != 1142 || r._1 != 6.5) return 3;
    if (area(s, &e, &u, 0, stdout) != 42) return 4;
    if (sizeof(Wire) != 5 || sizeof(Color) != 1 || sizeof(Line) != 64) return 5;
    if (text_length(0, 9) != 9) return 6;
    return (int)answer();
}
