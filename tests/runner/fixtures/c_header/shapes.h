#ifndef SHAPES_H
#define SHAPES_H

#include <stdbool.h>
#include <stdint.h>
#include "lib.h"
#include <stdio.h>

#ifndef SULTANC_ALIGNED
#if defined(_MSC_VER) && !defined(__clang__)
#define SULTANC_ALIGNED(n) __declspec(align(n))
#else
#define SULTANC_ALIGNED(n) __attribute__((aligned(n)))
#endif
#endif

typedef struct Point Point;
typedef struct Node Node;
typedef struct tuple_int32_t_double tuple_int32_t_double;
typedef struct Wire Wire;
typedef struct Line Line;
typedef struct Pair_int32_t Pair_int32_t;
typedef struct Text Text;

typedef enum Kind {
    Kind_open,
    Kind_closed,
} Kind;

typedef uint8_t Color;
enum {
    Color_red,
    Color_green,
    Color_blue,
};

/**
 * A point of the plane.
 */
struct Point {
    /**
     * To the right.
     */
    double x;
    double y;
};

struct tuple_int32_t_double {
    int32_t _0;
    double _1;
};

#pragma pack(push, 1)
struct Wire {
    uint8_t tag;
    uint32_t length;
};
#pragma pack(pop)

struct Pair_int32_t {
    int32_t first;
    int32_t second;
};

struct Node {
    Node *next;
    Point value;
    int32_t class_;
};

struct SULTANC_ALIGNED(64) Line {
    int64_t words[4];
    const Color *color;
};

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Adds one to both coordinates.
 *
 * The end of a comment, * /, does no harm in it.
 */
Point point_next(Point p);

double node_sum(const Node *first);

tuple_int32_t_double mix(
    Wire w,
    const Line *l,
    double m,
    const Kind *k,
    const Color *c,
    Pair_int32_t g);

int32_t area(size s, const struct edge *e, union word *w, visitor v, FILE *out);

int64_t text_length(const Text *t, int64_t register_);

int64_t answer(void);

/* Not declared, C has no form for it: not a C name */

#ifdef __cplusplus
}
#endif

#endif /* SHAPES_H */
