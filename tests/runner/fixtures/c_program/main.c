/* A C program linked with objects of SultanC (tests/runner/suites/objects.sn):
   EN and AR name the objects or shared libraries it has, SHARED says which.
   Run with one argument. */
#include <pthread.h>
#include <string.h>

#ifdef SHARED
#define EXPORTED 0
#else
#define EXPORTED 1
#endif

#define CHECK(PART)                                      \
    extern int add_square_##PART(int);                   \
    extern int arguments_##PART(void);                   \
    extern int started_##PART(void);                     \
    extern int next_call_##PART(void);                   \
    extern int next_seen_##PART(void);                   \
    extern int level_##PART, *level_address_##PART;      \
    extern const int table_##PART[3];                    \
    extern const char *title_##PART;                     \
    extern __thread int turn_##PART;                     \
    extern __attribute__((weak)) int inner_##PART;       \
    extern __attribute__((weak)) int __start_levels_##PART; \
    extern int sum_##PART(void);                         \
    int option_##PART(void) { return 8; }                \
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
        if (sum_##PART() != 27 || level_address_##PART != &level_##PART) return 8; \
        level_##PART = 10;                               \
        turn_##PART += 2;                                \
        if (sum_##PART() != 37 || table_##PART[2] != 3) return 9; \
        if (strcmp(title_##PART, "title")) return 1;     \
        if ((&inner_##PART != 0) != EXPORTED) return 2;  \
        if (EXPORTED && &__start_levels_##PART != &level_##PART) return 3; \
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
