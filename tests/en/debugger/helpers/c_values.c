/* The C file of c_values.sn. */
struct point { int x; short y; char name[8]; struct point *next; };
union word { unsigned bits; float number; };
enum color { RED, GREEN = 5, BLACK = -1 };
typedef struct { unsigned low : 3; unsigned mid : 5; int full; } fields;
typedef int (*operation)(int, int);

static int table[4] = {1, 2, 3, 4};
struct point origin = {7, 8, "zero", 0};

static int add(int a, int b) { return a + b; }

int work(struct point *place, int count, struct point copy)
{
    static int calls;
    int local[3] = {10, 20, 30};
    int grid[2][3] = {{1, 2, 3}, {4, 5, 6}};
    struct point here = {1, 2, "abc", place};
    union word both = {.number = 1.0f};
    enum color shade = GREEN;
    fields packed = {5, 9, -3};
    operation run = add;
    int *second = &local[1];
    double half = 2.5;
    calls++;
    for (int i = 0; i < count; i++) {
        int twice = i * 2;
        local[i % 3] += twice;             /* BP:v_loop */
    }
    int sum = run(local[0], *second) + grid[1][2] + here.x + (int)both.number + shade + packed.mid;
    sum += packed.low + (int)half + copy.x + table[1] + calls + (place->next == &origin);
    return sum;                            /* BP:v_all */
}

int start(void)
{
    struct point first = {3, 4, "first", &origin};
    return work(&first, 3, origin);
}
