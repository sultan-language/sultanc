#include "objects.h"
int table[4] = {1, 2, 3, 4};
int grid[2][3] = {{1, 2, 3}, {4, 5, 6}};
const char banner[] = "hello";
struct point origin = {10, 20};
const struct point limit = {100, 200};
struct point corners[3] = {{1, 2}, {3, 4}, {5, 6}};
int *cursor = &table[2];
int counter = 7;
const int fixed = 9;
static int hidden[2] = {5, 6};
int table_sum(void) {
    int sum = hidden[0];
    for (int i = 0; i < 4; i++) sum += table[i];
    return sum;
}
int read_counter(void) { return counter; }
int origin_x(void) { return origin.x; }
