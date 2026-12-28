/* The operator `__pragma` of Microsoft's headers: its tokens are a #pragma line
   after the macros in them are expanded, parentheses included. */
#define PACKING 1
#define BEGIN_PACKED __pragma(pack(push, PACKING))
#define END_PACKED __pragma(pack(pop))

BEGIN_PACKED
struct packed { char tag; int value; };
END_PACKED
struct plain { char tag; int value; };

_Static_assert(sizeof(struct packed) == 5, "packed");
_Static_assert(sizeof(struct plain) == 8, "plain");

__pragma(warning(push)) __pragma(warning(disable: 4996))
int value_of(struct packed *p) { __pragma(warning(suppress: 4100)) return p->value; }
__pragma(warning(pop))

/* An inline function that other objects may define too. */
__inline int twice(int x) { return x * 2; }
int four_times(int x) { return twice(twice(x)); }
