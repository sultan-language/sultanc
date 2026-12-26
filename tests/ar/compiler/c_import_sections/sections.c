#include "sections.h"

// The entries of the table stand in two files; its ends are symbols of the
// linker, or sections whose names sort before and after it.
KEEP SECTION(TABLE) static int first = 1;
KEEP SECTION(TABLE) static int second = 2;

#if defined(__APPLE__)
extern int table_start[] __asm("section$start$__DATA$table");
extern int table_end[] __asm("section$end$__DATA$table");
#elif defined(_WIN32)
SECTION("table$a") int table_start[1] = {0};
SECTION("table$z") int table_end[1] = {0};
#else
extern int __start_table[], __stop_table[];
#define table_start __start_table
#define table_end __stop_table
#endif

SECTION(FIXED) const int fixed = 5;
SECTION(STEPS) __attribute__((noinline)) int twice(int value) { return value * 2; }

// A function whose address the program's start finds in its list. A
// WebAssembly module has no such list.
#if defined(__wasm__)
static int started = 13;
#else
static int started;
static void start(void) { started += 13; }
KEEP SECTION(STARTERS) static void (*const starter)(void) = start;
#endif

int all(void) {
    int sum = 0;
    for (int *p = table_start; p < table_end; p++) sum += *p;
    return sum + fixed + twice(7) + started;
}
