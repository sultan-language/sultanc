#include "names.h"
enum color next_color(enum color c) { return c == RED ? GREEN : RED; }
int lamp(void) { return LAMP_ON; }
handle *open_handle(int *value) { *value += 1; return value; }
double corner(matrix m) { return m[1][2]; }
