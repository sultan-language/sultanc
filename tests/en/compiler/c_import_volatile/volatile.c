#include <signal.h>
#include <sys/mman.h>
#include <unistd.h>

#ifndef MAP_ANONYMOUS
#define MAP_ANONYMOUS MAP_ANON
#endif

/* A page nothing may touch: the first access of it faults, and the handler
   opens it and counts. An access the compiler dropped is not counted. */
static char *page;
static long page_size;
static volatile int touched;

static void open_page(int signal_number)
{
    (void)signal_number;
    touched++;
    mprotect(page, page_size, PROT_READ | PROT_WRITE);
}

static void close_page(void) { mprotect(page, page_size, PROT_NONE); }

struct flags {
    volatile unsigned ready : 1, mode : 7, count : 24;
};

struct mixed {
    char tag;
    volatile unsigned short low : 5, high : 11;
    volatile unsigned long long wide : 40;
};

struct __attribute__((packed)) shifted {
    char tag;
    volatile int value;
};

typedef void operation(void *);
static void read_char(void *p) { *(volatile char *)p; }
static void read_short(void *p) { *(volatile short *)p; }
static void read_int(void *p) { *(volatile int *)p; }
static void read_long(void *p) { *(volatile long long *)p; }
static void read_float(void *p) { *(volatile float *)p; }
static void read_double(void *p) { *(volatile double *)p; }
static void read_pointer(void *p) { *(char *volatile *)p; }
static void read_bool(void *p) { *(volatile _Bool *)p; }
static void read_field(void *p) { ((struct flags *)p)->mode; }
static void read_shifted(void *p) { ((struct shifted *)p)->value; }
static void read_void(void *p) { (void)*(volatile int *)p; }
static void write_int(void *p) { *(volatile int *)p = 5; }
static void write_field(void *p) { ((struct flags *)p)->ready = 1; }

static operation *const operations[] = {
    read_char, read_short, read_int, read_long, read_float, read_double, read_pointer,
    read_bool, read_field, read_shifted, read_void, write_int, write_field
};

int volatile_accesses(void)
{
    page_size = sysconf(_SC_PAGESIZE);
    page = mmap(0, page_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (page == MAP_FAILED) return __LINE__;
    signal(SIGSEGV, open_page);
    signal(SIGBUS, open_page);
    for (unsigned i = 0; i < sizeof operations / sizeof *operations; i++) {
        touched = 0;
        close_page();
        operations[i](page);
        if (touched != 1) return 1000 + i;
    }
    return 0;
}

int volatile_values(void)
{
    volatile signed char c = -5;
    volatile unsigned short s = 65535;
    volatile int i = -7;
    volatile unsigned long long l = 0x1122334455667788ull;
    volatile float f = 1.5f;
    volatile double d = -2.25;
    volatile _Bool b = 3;
    volatile long double e = 4.5L;
    int target = 9;
    int *volatile p = &target;
    if (c != -5 || s != 65535 || i != -7) return __LINE__;
    if (l != 0x1122334455667788ull || f != 1.5f || d != -2.25) return __LINE__;
    if (b != 1 || e != 4.5L || *p != 9) return __LINE__;
    c += 6; s++; i *= 2; l >>= 32; f += 1; d *= 2; e -= 1;
    if (c != 1 || s != 0 || i != -14) return __LINE__;
    if (l != 0x11223344 || f != 2.5f || d != -4.5 || e != 3.5L) return __LINE__;

    volatile struct flags g = { 1, 5, 1000 };
    g.mode = 100;
    g.count += 24;
    if (g.ready != 1 || g.mode != 100 || g.count != 1024) return __LINE__;
    g.ready = 0;
    if (g.ready != 0 || g.mode != 100 || g.count != 1024) return __LINE__;

    struct mixed m = { 'x', 3, 1000, 0xffffffffffull };
    m.high = 2047;
    m.low = 9;
    m.wide = m.wide - 1;
    if (m.tag != 'x' || m.low != 9 || m.high != 2047 || m.wide != 0xfffffffffeull) return __LINE__;

    struct shifted h = { 'y', 1 };
    h.value = -h.value;
    if (h.tag != 'y' || h.value != -1) return __LINE__;
    return 0;
}
