#ifndef LIB_H
#define LIB_H
typedef struct { int width; int height; } size;
struct edge { double length; };
union word { int i; float f; };
typedef int (*visitor)(int);
#endif
