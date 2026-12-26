// Structures with long double members, and long double itself, passed and
// returned by value: called by name from another C file and through pointers.
typedef long double L;
struct one { L a; };
struct two { L a, b; };
struct first { L a; int b; };
struct last { int a; L b; };
struct mixed { double a; L b; };
struct array { L a[2]; };
struct inner { struct one a; };
struct four { L a, b, c, d; };
struct five { L a[5]; };
union either { L a; double b; };
#define EACH(X) X(one, v.a) X(two, v.a + v.b) X(first, v.a + v.b) X(last, v.a + v.b) X(mixed, v.a + v.b) \
    X(array, v.a[0] + v.a[1]) X(inner, v.a.a) X(four, v.a + v.b + v.c + v.d) X(five, v.a[0] + v.a[4])
#define DECLARE(T, SUM) struct T pass_##T(int k, struct T v, L x, struct T w, double d); L sum_##T(struct T v);
EACH(DECLARE)
union either pass_either(int k, union either v, L x, union either w, double d);
L scalar(L x, int k, L y, double d, L z);
