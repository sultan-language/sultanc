/* A file with its own `struct node`, `item` and LIMIT; shapes.c has others. */
struct node { int value; struct node *next; };
typedef struct { struct node *first; } item;
enum { LIMIT = 3 };
typedef union { int whole; char bytes[4]; } parts;

int area_of(void *shape);
void *make_shape(int side);
int check();                       /* no prototype: shapes.c has int check(int) */
void abort();

int list_sum(void) {
    struct node c = { 3, 0 }, b = { 2, &c }, a = { 1, &b };
    item list = { &a };
    parts p = { 0x01010101 };
    int sum = p.bytes[2] == 1 ? 0 : 100, count = 0;
    for (struct node *n = list.first; n && count < LIMIT; n = n->next, count++) sum += n->value;
    if (sum != 6) abort();
    return sum;
}

int shape_from_list(void) { return area_of(make_shape(LIMIT)) + check(4); }
