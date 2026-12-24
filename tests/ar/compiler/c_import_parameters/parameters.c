/* Transparent unions, and constant expressions over parameters. */

#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)
#define LENGTH(a) (sizeof(a) / sizeof((a)[0]))

typedef union { const int *i; const char *c; void *v; } any __attribute__((__transparent_union__));
union number { long a; unsigned long b; } __attribute__((transparent_union));

extern int first_of(any p, int n);

static int take(int k, any p, union number t) {
    if (k == 1) return *p.i + (int)t.a;
    if (k == 2) return p.c[1] + (int)t.b;
    p.v = &k;
    return *p.i;
}
static int pass(any p) { return take(1, p, 5ul); }
static int (*volatile through)(int, any, union number) = take;

int union_arguments(int n) {
    int x = 7;
    any a;
    union number t = { 3 };
    a.i = &x;
    CHECK(take(1, &x, 1l) == 8 && take(2, "ab", 2ul) == 'b' + 2 && take(3, 0, t) == 3);
    CHECK(pass(&x) == 12 && pass(a) == 12 && through(n, a, t) == 10);
    CHECK(first_of(&x, 1) == 8 && first_of(a, 2) == 9 && first_of(0, 1) == -1);
    return 0;
}

struct names { const char *all[6]; };
static char room[64];

static int measured(struct names *names, const char *text, int count) {
    _Static_assert(LENGTH(names->all) == 6, "names");
    _Static_assert(__builtin_types_compatible_p(__typeof(text), const char *), "text");
    _Static_assert(sizeof(count) == sizeof(int) && sizeof *text == 1, "count");
    char copy[sizeof names->all];
    CHECK(sizeof copy == 6 * sizeof(char *) && names == 0 && text == 0 && count == 3);
    {
        char room[LENGTH(names->all)];
        _Static_assert(sizeof room == 6, "inner");
        CHECK(sizeof room == 6);
    }
    CHECK(sizeof room == 64);
    return 0;
}
int parameter_constants(int n) { return measured(0, 0, n); }
