/* A ring of ints, shared by the files of the program. */
#ifndef RING_H
#define RING_H
struct ring { int items[4]; unsigned used; const char *str; };
void ring_push(struct ring *r, int value);
struct ring *ring_reset(struct ring *r, const char *str);
int ring_total(const struct ring *r);
int ring_push_all(struct ring *r, int count, ...);
int ring_double_first(struct ring *r);
#endif
