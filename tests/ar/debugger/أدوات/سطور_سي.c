/* ملف سي للبرنامج سطور_سي.sn. */
#include "سطور_سي.h"

struct node { int value; struct node *next; };
static struct node nodes[2] = { { 7, 0 }, { 11, &nodes[0] } };

int total(const int *items, int count)
{
    int sum = nodes[1].next->value;         /* BP:بداية_سي */
    for (int i = 0; i < count; i++) {
        int item = items[i];
        sum += scaled(item);                 /* BP:حلقة_سي */
    }
    return sum;                        /* BP:إرجاع_سي */
}

#line 40 "grammar.y"
int from_grammar(int token)
{
    return token + 1;
}
