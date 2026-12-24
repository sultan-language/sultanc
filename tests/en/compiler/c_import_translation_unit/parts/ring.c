/* Included by queue.c, never imported on its own. */
#include <stdarg.h>
#include "ring.h"

static unsigned slot(const struct ring *r) { return r->used % 4; }

void ring_push(struct ring *r, int value) { r->items[slot(r)] = value; r->used++; }

struct ring *ring_reset(struct ring *r, const char *str) {
    for (int i = 0; i < 4; i++) i[r->items] = 0;
    r->used = 0;
    r->str = str;
    return r;
}

int ring_total(const struct ring *r) {
    int total = 0;
    for (int i = 0; i < 4; i++) total += r->items[i];
    return total;
}

int ring_push_all(struct ring *r, int count, ...) {
    va_list values;
    va_start(values, count);
    for (int i = 0; i < count; i++) ring_push(r, va_arg(values, int));
    va_end(values);
    return ring_total(r);
}
