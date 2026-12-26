/* Clang's overloadable functions, and _Generic. Each function returns 0, or
   the line that failed. */
#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)
#define OVER __attribute__((overloadable))

static int OVER size_of(int x) { return 4 + x; }
static int OVER size_of(double x) { return 8 + (int)x; }
static int OVER size_of(const char *x) { return x[0]; }
static int OVER size_of(int x, int y) { return x * y; }
static int OVER size_of(unsigned char x) { return 1 + x; }

int overloads_chosen(void) {
    unsigned char byte = 2;
    float single = 3;
    CHECK(size_of(1) == 5 && size_of(2.5) == 10);
    CHECK(size_of("A") == 65 && size_of(6, 7) == 42);
    CHECK(size_of(byte) == 3 && size_of(single) == 11);
    return 0;
}

#define KIND(x) _Generic((x), int: 1, double: 2, const int *: 3, default: 4)
enum { of_int = KIND(0), of_double = KIND(0.0), of_long = KIND(0L) };
_Static_assert(of_int == 1 && of_double == 2 && of_long == 4, "the selection is a constant");

int overloads_generic(void) {
    const int fixed = 3;
    CHECK(KIND(fixed) == 1 && KIND(&fixed) == 3);
    return 0;
}
