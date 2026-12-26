struct box { int count; double items[4]; };
static struct box one = { 4, { 10, 11, 12, 9 } };

struct box *open_box(void) { return &one; }

long double total(struct box *b, int from) {
    long double sum = 0;
    for (int i = from; i < b->count; i++) {
        if (b->items[i] < 0) continue;
        sum += b->items[i];
    }
    return sum;
}
