/* A C program linked with objects of SultanC (tests/runner/suites/objects.sn):
   EN and AR name the objects it has. Run with one argument. */
#define CHECK(PART)                                      \
    extern int add_square_##PART(int);                   \
    extern int arguments_##PART(void);                   \
    extern int started_##PART(void);                     \
    static int check_##PART(void) {                      \
        if (started_##PART() != 5) return 1;             \
        if (arguments_##PART() != 2) return 2;           \
        if (add_square_##PART(4) != 30) return 3;        \
        if (add_square_##PART(5) != 55) return 4;        \
        return 0;                                        \
    }

#ifdef EN
CHECK(en)
#endif
#ifdef AR
CHECK(ar)
#endif

int main(void) {
    int failed = 0;
#ifdef EN
    failed = failed * 10 + check_en();
#endif
#ifdef AR
    failed = failed * 10 + check_ar();
#endif
    return failed ? failed : 42;
}
