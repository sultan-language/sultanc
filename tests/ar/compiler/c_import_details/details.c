// Each function returns 0, or the line that failed.
typedef __SIZE_TYPE__ size_t;
typedef __builtin_va_list va_list;
#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)

struct bits {
    unsigned three : 3;
    int four : 4;
    unsigned whole : 32;
    unsigned long long forty : 40;
};

int bit_field_values(void) {
    struct bits b = { 7, -1, 0, 0 };
    // A field narrower than int is an int in an expression (C17 6.3.1.1p2).
    CHECK(b.three - 8 < 0);
    CHECK(-b.three < 0);
    CHECK(b.whole - 1 > 0);
    CHECK(sizeof(b.three + 0) == sizeof(int));
    // An assignment has the value the field then holds (6.5.16p3).
    CHECK((b.three = 9) == 1);
    CHECK((b.four = 9) == -7);
    CHECK((b.three += 7) == 0);
    CHECK(--b.three == 7);
    CHECK(b.three++ == 7 && b.three == 0);
    b.three = 5;
    CHECK((b.three -= 6) == 7);
    b.forty = ~0ull;
    CHECK(b.forty >> 39 == 1);
    return 0;
}

struct pair { int first, second; };
struct nested { struct pair pair; int list[3]; };
union number { double whole; int half[2]; };
union number old_union = { whole: -0.25 };
struct pair old_pair = { second: 4, first: 3 };
struct nested zeroed = { .pair = 1, 2, .list = 3, 4, 5 };

int designators(void) {
    CHECK(old_union.whole == -0.25);
    CHECK(old_pair.first == 3 && old_pair.second == 4);
    CHECK(zeroed.pair.second == 2 && zeroed.list[2] == 5);
    struct pair here = { second: old_pair.first };
    CHECK(here.first == 0 && here.second == 3);
    return 0;
}

struct tail { char size; int items[]; };
struct tail three_items = { 3, { 10, 20, 30 } };
int after_items = 99;

int flexible_array(void) {
    CHECK(sizeof(three_items) == 4);
    CHECK(three_items.items[0] == 10 && three_items.items[2] == 30);
    CHECK(after_items == 99);
    three_items.items[2] = 31;
    CHECK(after_items == 99);
    return 0;
}

static double square(int x, ...) { return x * x; }
static double last_of(int n, ...) {
    va_list list;
    __builtin_va_start(list, n);
    double d = 0;
    while (n--) d = __builtin_va_arg(list, double);
    __builtin_va_end(list);
    return d;
}
static double through(double (*f)(int, ...), int x) { return f(x, 1.5, 2.5, 3.5); }

int variadic_pointer(void) {
    CHECK(through(square, 3) == 9);
    CHECK(through(last_of, 3) == 3.5);
    return 0;
}

// The name in parentheses, so that a macro of the name does not apply.
int (added)(int a, int b) { return a + b; }
static int *(address)(int *p, size_t i) { return &p[i]; }

static int calls;
static int counted(int n) { calls++; return n; }
static int sum_rows(int n, int rows[counted(n)][n]) { return rows[1][n - 1]; }

int parameters(void) {
    int rows[2][3] = { { 1, 2, 3 }, { 4, 5, 6 } };
    CHECK(added(2, 3) == 5);
    CHECK(*address(rows[0], 4) == 5);
    CHECK(sum_rows(3, rows) == 6);
    CHECK(calls == 1);
    return 0;
}

int statements(void) {
    __label__ never_used, out;
    int n = 1;
    goto out;
    n = 2;
out:
    CHECK(n == 1);
    int z = 5;
    CHECK(__builtin_expect(z > 4, z++) && z == 6);
    CHECK(sizeof(__builtin_expect(1, 1)) == sizeof(long));
    __attribute__((unused)) int marked = 3, other = 4;
    CHECK(marked + other == 7);
    return 0;
}

__attribute__((aligned(64))) static void aligned_function(void) {}

int alignments(void) {
    __attribute__((aligned(32))) char one;
    CHECK(__alignof__(one) == 32);
    CHECK(__alignof__(aligned_function) == 64);
    CHECK(((size_t)&one & 31) == 0);
    return 0;
}
