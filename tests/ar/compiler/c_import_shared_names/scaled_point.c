struct point { long x; long y; };
struct scale { int factor; };
static struct point place = { 3, 4 };
struct point *wide_place(void) { return &place; }
long scaled_wide_point(struct point *point, struct scale *scale) { return (point->x + point->y) * scale->factor; }
