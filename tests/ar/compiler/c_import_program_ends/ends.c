/* What runs before main and after a scope, and the names one definition may
   have (GCC manual, "Common Function Attributes" and "Common Variable
   Attributes"). */
#include <stdio.h>
#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)

static int started, order;
__attribute__((constructor(200))) static void second(void) { order = order * 10 + 2; }
__attribute__((constructor(101))) static void first(void) { order = order * 10 + 1; started = 1; }
__attribute__((destructor)) static void last(void) { puts("destructor"); }

static int closed;
static void close_it(int *handle) { closed = closed * 10 + *handle; }

static int scope(int early) {
    __attribute__((cleanup(close_it))) int a = 1;
    __attribute__((cleanup(close_it))) int b = 2;
    if (early) return a + b;
    { __attribute__((cleanup(close_it))) int c = 3; }
    return 0;
}

int real_name(int x) { return x + 1; }
int other_name(int x) __attribute__((alias("real_name")));
extern int absent(int) __attribute__((weak));
__attribute__((weak)) int replaceable(void) { return 6; }

static int chosen(int x) { return x * 2; }
static void *choose(void) { return (void *)chosen; }
int dispatched(int) __attribute__((ifunc("choose")));

int program_start(void) { CHECK(started == 1 && order == 12); return 0; }

int program_scopes(void) {
    CHECK(scope(1) == 3 && closed == 21);
    closed = 0;
    CHECK(scope(0) == 0 && closed == 321);
    return 0;
}

int program_names(void) {
    CHECK(other_name(4) == 5 && !absent && replaceable() == 6);
#ifdef __ELF__
    CHECK(dispatched(4) == 8);
#endif
    return 0;
}

void program_output(void) { printf("no newline, not flushed by the program;"); }
