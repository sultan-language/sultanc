/* Initializers of objects with static and automatic storage. */

#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)
#define LENGTH(a) (sizeof(a) / sizeof((a)[0]))

struct item { int a, b[3]; long n; };
struct bits { int a; int : 3; int b : 4; unsigned c : 5; int : 0; };
struct named { int k; union { int u; float f; }; struct { int x, y; }; int z; };

static int same(const struct item *s, int a, int b0, int b1, int b2, long n) {
    return s->a == a && s->b[0] == b0 && s->b[1] == b1 && s->b[2] == b2 && s->n == n;
}

/* The length is known to every later constant expression. */
static const char *const words[] = { [2] = "two", [5] = "five", "six", [1] = "one" };
_Static_assert(LENGTH(words) == 7, "words");
static const char text[] = "hello" " you";
enum { TEXT_SIZE = sizeof text };
static int matrix[][2] = { 1, 2, 3, 4, 5, 6, { 7 }, 8, 9 };
_Static_assert(LENGTH(matrix) == 5, "matrix");
static struct item flat[] = { 1, 2, 3, 4, 5, { 6, { 7 } }, 8, { 9 }, 10 };
_Static_assert(LENGTH(flat) == 3, "flat");
static int range[] = { [1 ... 9] = 4, 5 };
static char range_size[LENGTH(range)];

int completed_arrays(int n) {
    static int inner[] = { 1, 2 };
    int local[] = { n, 2, 3 };
    _Static_assert(sizeof inner == 2 * sizeof(int) && LENGTH(local) == 3, "local");
    CHECK(TEXT_SIZE == 10 && sizeof range_size == 11);
    CHECK(words[6][0] == 's' && words[0] == 0 && matrix[2][1] == 6 && matrix[3][1] == 0 && matrix[4][1] == 9);
    CHECK(same(&flat[0], 1, 2, 3, 4, 5) && same(&flat[1], 6, 7, 0, 0, 0) && same(&flat[2], 8, 9, 0, 0, 10));
    CHECK(range[0] == 0 && range[1] == 4 && range[9] == 4 && range[10] == 5 && inner[1] + local[0] == 3);
    return 0;
}

static struct item after[] = { [1].a = 5, 6, 7, 8, 77, 9, [0].b[1] = 3, 4, 88, [4] = { 0 } };
static struct bits fields[] = { 1, 2, 3, 4, 5, 6, { .b = 1, 2 } };
static struct named one = { .x = 4, 5, 6 }, many[] = { { .f = 1.5f, 7, 8, 9 }, 1, 2, 3, 4, 5, [2].y = 6, 7 };
static struct item ranges[4] = { [1 ... 2] = { 3, { 4 }, 66 }, 5 };
static int grid[3][5] = { [1][1 ... 3] = 7, 8, 9, [0][4] = 1 };

int designated_members(void) {
    CHECK(LENGTH(after) == 5 && same(&after[0], 0, 0, 3, 4, 88) && same(&after[1], 5, 6, 7, 8, 77) && after[2].a == 9);
    CHECK(fields[1].a == 4 && fields[1].b == 5 && fields[1].c == 6 && fields[2].b == 1 && fields[2].c == 2);
    CHECK(one.k == 0 && one.x == 4 && one.y == 5 && one.z == 6);
    CHECK(many[0].f == 1.5f && many[0].x == 7 && many[0].z == 9 && many[1].y == 4 && many[2].y == 6 && many[2].z == 7);
    CHECK(same(&ranges[1], 3, 4, 0, 0, 66) && same(&ranges[2], 3, 4, 0, 0, 66) && ranges[3].a == 5);
    CHECK(grid[1][1] == 7 && grid[1][3] == 7 && grid[1][4] == 8 && grid[2][0] == 9 && grid[0][4] == 1);
    return 0;
}

struct pair { struct item i, j; int k; };
static struct pair fixed = { .i = { 1, { 2, 3, 4 }, 5 }, .j.a = 6, .i.b[1] = 9, .j = { .n = 3 }, 4 };
static struct item make(int a) { struct item r = { a, { a + 1 } }; return r; }

int overridden_members(int n) {
    struct pair p = { .i = { n, { 2, 3, 4 }, 5 }, .j.a = n, .i.b[1] = n + 8, .j = { .n = 3 }, 4 };
    struct item s[] = { [1] = make(3), [1].b[2] = 5, 6, [0] = { n }, make(9), [0].n = 3 };
    CHECK(same(&fixed.i, 1, 2, 9, 4, 5) && same(&fixed.j, 0, 0, 0, 0, 3) && fixed.k == 4);
    CHECK(same(&p.i, 1, 2, 9, 4, 5) && same(&p.j, 0, 0, 0, 0, 3) && p.k == 4);
    CHECK(LENGTH(s) == 2 && same(&s[0], 1, 0, 0, 0, 3) && same(&s[1], 9, 10, 0, 0, 0));
    return 0;
}

struct view { struct item *q; int z; struct item w; int *r; };
static struct view kept = { &(struct item){ 1, { 2, 3, 4 }, 5 }, 9, { 7, 8 }, (int[]){ 5, 6, 7 } };
static int *lists[] = { (int[]){ 1, 2 }, [2] = (int[]){ 3, 4 }, (int[3]){ [2] = 8 } };
static int *number = &(int){ 12 };

int compound_literals(int n) {
    struct view v = { &(struct item){ n, { 2, n + 2 }, 5 }, 9, { 7, 8 }, (int[]){ 5, n + 5 } };
    CHECK(same(kept.q, 1, 2, 3, 4, 5) && kept.z == 9 && same(&kept.w, 7, 8, 0, 0, 0) && kept.r[2] == 7);
    CHECK(same(v.q, 1, 2, 3, 0, 5) && v.z == 9 && same(&v.w, 7, 8, 0, 0, 0) && v.r[1] == 6);
    CHECK(LENGTH(lists) == 4 && lists[0][1] == 2 && lists[1] == 0 && lists[2][0] == 3 && lists[3][2] == 8);
    *number += n;
    kept.q->b[2] += n;
    CHECK(*number == 13 && kept.q->b[2] == 5);
    return 0;
}
