struct box;
struct box *open_box(void);
long double total(struct box *b, int from);

int add_total(struct box *b) { total(b, 0); return 42; }
int box_total(void) { return add_total(open_box()); }
