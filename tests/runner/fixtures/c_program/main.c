/* A C program linked with objects of SultanC (tests/runner/suites/objects.sn):
   EN and AR name the objects or shared libraries it has. Run with one argument. */
#include <pthread.h>

#define CHECK(PART)                                      \
    extern int add_square_##PART(int);                   \
    extern int arguments_##PART(void);                   \
    extern int started_##PART(void);                     \
    extern int next_call_##PART(void);                   \
    extern int next_seen_##PART(void);                   \
    static void *in_thread_##PART(void *result) {        \
        next_call_##PART();                              \
        next_seen_##PART();                              \
        *(int *)result = next_call_##PART() * 10 + next_seen_##PART(); \
        return 0;                                        \
    }                                                    \
    static int check_##PART(void) {                      \
        int result = 0;                                  \
        pthread_t thread;                                \
        if (started_##PART() != 5) return 1;             \
        if (arguments_##PART() != 2) return 2;           \
        if (add_square_##PART(4) != 30) return 3;        \
        if (add_square_##PART(5) != 55) return 4;        \
        if (next_call_##PART() != 4 || next_seen_##PART() != 8) return 5; \
        if (pthread_create(&thread, 0, in_thread_##PART, &result) || pthread_join(thread, 0)) return 6; \
        if (result != 59 || next_call_##PART() != 5) return 7; \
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
