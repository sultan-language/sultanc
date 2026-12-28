/* A header before the block a pointer names, as an allocator keeps it: every
   width, signed and not, read and written at offsets below 0. */
typedef __UINT8_TYPE__ u8;
typedef __UINT16_TYPE__ u16;
typedef __UINT32_TYPE__ u32;
typedef __UINT64_TYPE__ u64;

struct header {
    double weight;
    float ratio;
    u32 mark;
    u64 owner;
    signed char level;
    u8 kind;
    short depth;
    u16 count;
    int size;
};

#define HEAD(p) ((struct header *)((char *)(p) - sizeof(struct header)))

static union { struct header head; char room[256]; } pool[4];

__attribute__((noinline)) void fill(void *block, double w, int k) {
    HEAD(block)->weight = w;
    HEAD(block)->ratio = (float)w;
    HEAD(block)->mark = 0x1d4a11;
    HEAD(block)->owner = (u64)k << 40;
    HEAD(block)->level = (signed char)-k;
    HEAD(block)->kind = (u8)(200 + k);
    HEAD(block)->depth = (short)(-300 - k);
    HEAD(block)->count = (u16)(65000 + k);
    HEAD(block)->size = -70000 - k;
}

__attribute__((noinline)) int check(void *block, double w, int k) {
    if (HEAD(block)->weight != w) return 1;
    if (HEAD(block)->ratio != (float)w) return 2;
    if (HEAD(block)->mark != 0x1d4a11) return 3;
    if (HEAD(block)->owner != (u64)k << 40) return 4;
    if (HEAD(block)->level != -k) return 5;
    if (HEAD(block)->kind != 200 + k) return 6;
    if (HEAD(block)->depth != -300 - k) return 7;
    if (HEAD(block)->count != 65000 + k) return 8;
    if (HEAD(block)->size != -70000 - k) return 9;
    return 0;
}

__attribute__((noinline)) void clear(void *block) {
    HEAD(block)->mark = 0;
    HEAD(block)->owner = 0;
    HEAD(block)->count = 0;
}

/* The two ends of what one instruction reaches, and past them. */
__attribute__((noinline)) u64 far_reads(u64 *p) {
    return p[-1] + p[-32] * 3 + p[-33] * 5 + p[-64] * 7;
}

int blocks_before(void) {
    void *a = pool[0].room + sizeof(struct header);
    void *b = pool[2].room + sizeof(struct header);
    int r;
    fill(a, 1.5, 3);
    fill(b, -2.25, 4);
    r = check(a, 1.5, 3);
    if (r) return r;
    r = check(b, -2.25, 4);
    if (r) return 10 + r;
    clear(a);
    if (HEAD(a)->mark || HEAD(a)->owner || HEAD(a)->count || HEAD(a)->size != -70003) return 20;
    if (check(b, -2.25, 4)) return 21;
    return 0;
}

int words_before(void) {
    static u64 words[80];
    int i;
    for (i = 0; i < 80; i++) words[i] = (u64)i * i;
    if (far_reads(words + 70) != 69u * 69 + 38u * 38 * 3 + 37u * 37 * 5 + 6u * 6 * 7) return 1;
    return 0;
}
