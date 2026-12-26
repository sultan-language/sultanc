/* `struct point` is point.c's, and `struct scale` scaled_point.c's, whose
   own `struct point` is another type. */
struct point { int x; };
struct scale { int factor; };
long scaled_wide_point(void *point, struct scale *scale);
void *wide_place(void);
int point_place(struct point *point);
static int scaled_point(struct point *point, struct scale *scale) { return point_place(point) * scale->factor; }
int both(void) {
    struct point point = { 7 };
    struct scale scale = { 2 };
    return scaled_point(&point, &scale) + (int)scaled_wide_point(wide_place(), &scale) * 2;
}
