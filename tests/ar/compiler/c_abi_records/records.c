/* Records by value across the C ABI, in both directions: functions of the C
   library that take and return them (complex numbers, laid out and passed as
   records of two floating members), functions of this file that SultanC calls,
   and SultanC functions this file calls through a pointer
   (compiler/sultanc_jisr/src/translate/value_passing.sn). */

/* Two doubles in two floating registers; two floats in one on x86-64. */
struct pair { double re, im; };
struct small_pair { float re, im; };
/* The same members reached through a union: opaque storage in SultanC, still
   a floating record to C. */
union pair_view { struct pair pair; double parts[2]; };

double cabs(struct pair);
struct pair csqrt(struct pair);
float cabsf(struct small_pair);
struct small_pair conjf(struct small_pair);
double cimag(union pair_view);
union pair_view conj(union pair_view);

int library_records(void) {
    struct pair p = { 3.0, 4.0 };
    if (cabs(p) != 5.0) return 1;
    struct pair root = csqrt(p);
    if (root.re != 2.0 || root.im != 1.0) return 2;
    struct small_pair s = { 6.0f, 8.0f };
    if (cabsf(s) != 10.0f) return 3;
    s = conjf(s);
    if (s.re != 6.0f || s.im != -8.0f) return 4;
    union pair_view v;
    v.pair = p;
    if (cimag(v) != 4.0) return 5;
    v = conj(v);
    if (v.parts[0] != 3.0 || v.parts[1] != -4.0) return 6;
    return 0;
}

/* One field of each class, a record larger than two registers, one with
   bit-fields, one packed, one aligned, and one of three bytes. */
struct mixed { double weight; int count; };
struct large { long words[4]; };
struct bits { unsigned low : 5; unsigned high : 11; long rest; };
struct __attribute__((packed)) packed_words { char tag; long word; };
struct aligned_words { long word; } __attribute__((aligned(16)));
struct three { char a, b, c; };

struct mixed mixed_twice(struct mixed m) { m.weight *= 2; m.count *= 2; return m; }
struct large large_reversed(struct large l) {
    struct large r = { { l.words[3], l.words[2], l.words[1], l.words[0] } };
    return r;
}
struct bits bits_of(unsigned low, unsigned high, long rest) {
    struct bits b = { low, high, rest };
    return b;
}
long bits_sum(int before, struct bits b) { return before + b.low + b.high + b.rest; }
struct packed_words packed_of(char tag, long word) {
    struct packed_words p = { tag, word };
    return p;
}
long packed_sum(struct packed_words p, long after) { return p.tag + p.word + after; }
static struct aligned_words aligned_next(int before, struct aligned_words a, int after) {
    a.word += before * 10 + after;
    return a;
}
struct three three_turned(struct three t) {
    struct three r = { t.c, t.a, t.b };
    return r;
}

/* SultanC functions (`@@c_abi`) called at their addresses. */
int call_mixed(unsigned long address) {
    struct mixed (*f)(struct mixed, int) = (struct mixed (*)(struct mixed, int))address;
    struct mixed m = { 1.5, 20 };
    m = f(m, 1);
    return m.weight == 2.5 && m.count == 21;
}
int call_large(unsigned long address) {
    struct large (*f)(int, struct large) = (struct large (*)(int, struct large))address;
    struct large l = { { 1, 2, 3, 4 } };
    l = f(10, l);
    return l.words[0] == 11 && l.words[1] == 2 && l.words[3] == 14;
}
int call_small_pair(unsigned long address) {
    struct small_pair (*f)(struct small_pair, double) = (struct small_pair (*)(struct small_pair, double))address;
    struct small_pair s = { 1.0f, 2.0f };
    s = f(s, 4.0);
    return s.re == 4.0f && s.im == 8.0f;
}

/* A function of this file with a record parameter and result, called back
   through a pointer the compiler cannot see through. */
typedef union pair_view (*view_function)(union pair_view, int);
static union pair_view view_scaled(union pair_view v, int n) {
    v.parts[0] *= n;
    v.parts[1] *= n;
    return v;
}
typedef struct aligned_words (*aligned_function)(int, struct aligned_words, int);
int call_back_aligned(void) {
    volatile aligned_function f = aligned_next;
    struct aligned_words a = { 7 };
    a = f(2, a, 3);
    return a.word == 30;
}
int call_back(void) {
    volatile view_function f = view_scaled;
    union pair_view v = { { 1.0, 2.0 } };
    v = f(v, 3);
    return v.parts[0] == 3.0 && v.parts[1] == 6.0;
}
