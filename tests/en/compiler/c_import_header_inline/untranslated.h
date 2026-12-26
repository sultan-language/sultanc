/* A header function whose body Jisr cannot compile (an asm statement) is
   left out; the header's other functions are imported. */
#ifndef UNTRANSLATED_H
#define UNTRANSLATED_H

static inline int good(int x) { return x + 1; }

static inline int with_asm(int x) {
    __asm__ volatile ("nop %3" : : "r" (x));
    return x;
}

#endif
