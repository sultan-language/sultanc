struct point { int x; int y; };
extern long table[3];
extern struct point origin;
extern __int128 big;
extern long counter;
extern _Thread_local long per_thread;
long read_counter(void);
long read_per_thread(void);

int use_objects(void) {
    if (table[0] + table[1] + table[2] != 6) return 1;
    table[2] = 30;
    if (origin.x != 4 || origin.y != 5) return 2;
    origin.y = 50;
    if ((long)(big >> 80) != 3) return 3;
    big = big + ((__int128)1 << 80);
    long *p = &counter;
    *p = *p + 1;
    if (read_counter() != 10) return 4;
    per_thread = per_thread + 1;
    if (read_per_thread() != 21) return 5;
    return 0;
}

long table_last(void) { return table[2]; }
int origin_y(void) { return origin.y; }
long big_top(void) { return (long)(big >> 80); }
