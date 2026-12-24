#include <math.h>
#include <pthread.h>

typedef struct point { double x; double y; } point;

#define SIDES 4

double distance_of(const point *p) { return sqrt(p->x * p->x + p->y * p->y); }

static void *store_sides(void *slot) {
    *(int *)slot = SIDES;
    return 0;
}

/* The sides, stored by another thread. */
int sides_by_thread(void) {
    pthread_t thread;
    int sides = 0;
    if (pthread_create(&thread, 0, store_sides, &sides) != 0) return -1;
    if (pthread_join(thread, 0) != 0) return -2;
    return sides;
}
