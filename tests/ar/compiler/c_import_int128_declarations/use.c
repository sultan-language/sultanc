struct wide { int k; __int128 v; };
__int128 mul_wide(long a, long b);
unsigned __int128 add_wide(int a, unsigned __int128 b);
struct wide make_wide(int k);
long sum_wide(struct wide w);
_BitInt(100) next_bits(_BitInt(100) x);

// Calls of another .c import's functions with 128-bit values.
int use_wide(void) {
    if (mul_wide(1L << 40, 1L << 40) != (__int128)1 << 80) return 1;
    if (add_wide(5, (unsigned __int128)1 << 127) != ((unsigned __int128)1 << 127) + 5) return 2;
    struct wide w = make_wide(3);
    if (w.k != 3 || w.v != (__int128)3 << 70) return 3;
    if (sum_wide(w) != 6) return 4;
    if (next_bits(-1) != 0) return 5;
    return 0;
}
