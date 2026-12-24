/* Calls what the unit queue.c defines. */
#include "parts/ring.h"

#define CHECK(c) do { if (!(c)) return __LINE__; } while (0)

int use_ring(void) {
    struct ring r;
    CHECK(ring_reset(&r, "name") == &r && r.str[0] == 'n' && r.used == 0);
    for (int i = 1; i <= 5; i++) ring_push(&r, i);
    CHECK(ring_total(&r) == 5 + 2 + 3 + 4 && ring_reset(&r, 0)->str == 0);
    return 0;
}

int use_variadic(void) {
    struct ring r;
    ring_reset(&r, 0);
    CHECK(ring_push_all(&r, 3, 10, 20, 30) == 60 && r.used == 3);
    CHECK(ring_double_first(&r) == 20 && ring_push_all(&r, 1, 7) == 77);
    return 0;
}
