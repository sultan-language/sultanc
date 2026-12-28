// Values turned from one byte order to the other where they are.
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;

static void turn16(u16 *p) { *p = __builtin_bswap16(*p); }
static void turn32(u32 *p) { *p = __builtin_bswap32(*p); }
static void turn64(u64 *p) { *p = __builtin_bswap64(*p); }

// The low half of a turned word is not the word's half turned.
static void turn_and_keep_half(u16 *p, u32 word) { *(u32 *)p = word; *p = (u16)__builtin_bswap32(*(u32 *)p); }

static u32 all[4] = { 0x01020304u, 0xFF000000u, 0x80u, 0u };

int swapped_in_place(void)
{
    u16 a = 0x0102;
    u32 b = 0x01020304u;
    u64 c = 0x0102030405060708ull;
    union { u32 word; u16 half[2]; } d;
    int i;

    turn16(&a);
    turn32(&b);
    turn64(&c);
    if (a != 0x0201 || b != 0x04030201u || c != 0x0807060504030201ull) return 1;

    turn_and_keep_half(d.half, 0x01020304u);
    if (d.half[0] != 0x0201 || d.half[1] != 0x0102) return 2;

    for (i = 0; i < 4; i++) all[i] = __builtin_bswap32(all[i]);
    if (all[0] != 0x04030201u || all[1] != 0xFFu || all[2] != 0x80000000u || all[3] != 0) return 3;

    all[1] = -all[1];
    all[2] = ~all[2];
    if (all[1] != 0xFFFFFF01u || all[2] != 0x7FFFFFFFu) return 4;
    return 0;
}
