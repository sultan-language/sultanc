/* The C file of c_lines.sn. */
#include "c_lines.h"

struct node { int value; struct node *next; };
static struct node nodes[2] = { { 7, 0 }, { 11, &nodes[0] } };

int total(const int *items, int count)
{
    int sum = nodes[1].next->value;         /* BP:c_first */
    for (int i = 0; i < count; i++) {
        int item = items[i];
        sum += scaled(item);                 /* BP:c_loop */
    }
    return sum;                        /* BP:c_return */
}

#line 40 "grammar.y"
int from_grammar(int token)
{
    return token + 1;
}
