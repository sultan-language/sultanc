/* A function type named by a typedef, used through pointers to it. */
typedef int step(int value);
typedef void done(void *data, const char *text);

struct steps { step *first; done *last; };

int apply(step *first, int value);
void finish(const struct steps *steps);
