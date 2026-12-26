/* The same names for other things. */
struct node { double x, y; };
typedef struct node item;
enum { LIMIT = 50 };
typedef union { long long whole; double real; } parts;

int abort(void);

int area_of(item *shape) {
    parts p; p.real = 1.0;
    if (shape->x > LIMIT || p.whole != 0x3ff0000000000000ll) abort();
    return (int)(shape->x * shape->y);
}

item *make_shape(int side) { static item made; made.x = side; made.y = side; return &made; }
int check(int x) { return x * 2; }
