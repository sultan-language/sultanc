// 128-bit integers in declarations: parameters, results and record
// fields (System V and AAPCS64 pass them in a register pair).
struct wide { int k; __int128 v; };

__int128 mul_wide(long a, long b) { return (__int128)a * b; }
unsigned __int128 add_wide(int a, unsigned __int128 b) { return b + (unsigned)a; }
int high_word(__int128 x) { return (int)(x >> 64); }
struct wide make_wide(int k) { struct wide w; w.k = k; w.v = (__int128)k << 70; return w; }
long sum_wide(struct wide w) { return (long)(w.v >> 70) + w.k; }
_BitInt(100) next_bits(_BitInt(100) x) { return x + 1; }
