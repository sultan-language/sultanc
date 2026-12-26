/* A header a unit includes: its static functions are compiled where they are
   used, and an inline function follows C99 or, marked gnu_inline, GNU C. */
static int unused_with_asm(void) { __asm__("no such instruction"); return 0; }
static inline int used(int x) { return x + 1; }
extern inline __attribute__((gnu_inline)) int replaced(int x) { return x + 100; }
inline int shared(int x) { return x * 3; }
