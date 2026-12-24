#ifndef RENDEROBJECT_H
#define RENDEROBJECT_H

#include "surv/render/renderobject.h"
#include "surv/core.h"

#ifndef VERTICES_SIZE
#   define VERTICES_SIZE 0xFFFF
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct color_t {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} Color;

typedef struct position_t {
    usize x;
    usize y;
    usize z;
} Position;

typedef struct vertex_t {
    Position position;
    Color color;
} Vertex;

Vertex* survAddVertices(Window* window, usize count);
int initRender(Window* window);
int reallocRender(Window* window);
unsigned int survGetVertexCount(Window* window);
#ifdef __cplusplus
}
#endif

#endif /* RENDEROBJECT_H */