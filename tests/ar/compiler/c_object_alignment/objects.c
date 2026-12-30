/* The alignment of objects (C17 6.7.5, `__attribute__((aligned))`): what a
   declaration asks for, of a type or of the object alone, for objects of each
   storage duration, in frames at every address. Each function answers a mask
   of the misaligned ones. */

typedef unsigned long long address;

struct record16 { long long a, b; } __attribute__((aligned(16)));
struct record64 { char c; } __attribute__((aligned(64)));

char before = 1;
long long file16[3] __attribute__((aligned(16))) = {5};
char file32[5] __attribute__((aligned(32))) = {6, 7};
_Alignas(64) char file64 = 8;
struct record64 file_record;
static char text32[3] __attribute__((aligned(32))) = "ab";
extern char later[3] __attribute__((aligned(64)));
char later[3] = {9};
_Thread_local char thread32[3] __attribute__((aligned(32))) = {4};
_Thread_local struct record64 thread_record;

/* x86-64 aligns an array of 16 bytes or more to 16 bytes. */
#ifdef __x86_64__
#define LARGE 16
#else
#define LARGE 4
#endif
static char between1;
static float large[5];
static char between2 = 2;
float large_values[4] = {1};
static char between3 = 3;
static const char large_text[16] = {4};

static int misaligned(const void *p, address n) { return ((address)p & (n - 1)) != 0; }

int file_objects(void) {
    int r = 0;
    r |= misaligned(file16, 16) << 0;
    r |= misaligned(file32, 32) << 1;
    r |= misaligned(&file64, 64) << 2;
    r |= misaligned(&file_record, 64) << 3;
    r |= misaligned(text32, 32) << 4;
    r |= misaligned(later, 64) << 5;
    r |= misaligned(thread32, 32) << 6;
    r |= misaligned(&thread_record, 64) << 7;
    r |= misaligned(large, LARGE) << 8;
    r |= misaligned(large_values, LARGE) << 9;
    r |= (__alignof__(large) != 4) << 10;
#ifdef __x86_64__
    r |= misaligned(large_text, LARGE) << 11;
#endif
    r |= (between1 + between2 + between3 != 5) << 12;
    return r;
}

/* The initial values are where the aligned objects are. */
int file_values(void) {
    return before == 1 && file16[0] == 5 && file16[2] == 0 && file32[0] == 6 && file32[1] == 7 && file64 == 8 &&
           text32[1] == 'b' && later[0] == 9 && thread32[0] == 4 && thread32[1] == 0 && file_record.c == 0;
}

int block_objects(void) {
    char first = 1;
    long long local16[2] __attribute__((aligned(16))) = {1, 2};
    _Alignas(32) char local32 = 3;
    char local64[3] __attribute__((aligned(64))) = {4};
    struct record16 record16 = {5, 6};
    struct record64 record64 = {7};
    float large_local[4] = {9};
    static char static64[3] __attribute__((aligned(64))) = {8};
    /* An array of unknown size whose initializer uses the block's objects. */
    const void *objects[] = {local16, &local32, local64, &record16, &record64, static64, large_local};
    address needed[] = {16, 32, 64, 16, 64, 64, LARGE};
    int r = 0;
    for (int i = 0; i < (int)(sizeof objects / sizeof *objects); i++) r |= misaligned(objects[i], needed[i]) << i;
    if (first + local16[1] + local32 + local64[0] + record16.b + record64.c + static64[0] + (int)large_local[0] != 40) r |= 1 << 8;
    return r;
}
