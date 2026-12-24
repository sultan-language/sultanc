/* A header that defines an external function for its one includer. */
int ring_double_first(struct ring *r) { return r->items[0] *= 2; }
