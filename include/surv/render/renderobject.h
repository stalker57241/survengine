#ifndef SURV_RENDER_OBJECT_H
#define SURV_RENDER_OBJECT_H

#define RENDER_OBJECT_MAX 32768

#include <stddef.h>
#include "surv/render/common.h"
#include "surv/render/window.h"
#include "surv/render/shaderprogram.h"

typedef unsigned int renderobject_t;

enum Usage {
	SURV_USAGE_STATIC_DRAW,
	SURV_USAGE_DYNAMIC_DRAW,
};

enum DrawMode {
    SURV_DRAW_TRIANGLES,
    SURV_DRAW_TRIANGLE_STRIP,
    SURV_DRAW_TRIANGLE_FAN,
    SURV_DRAW_LINES,
    SURV_DRAW_LINE_STRIP,
    SURV_DRAW_POINTS,
};

enum Type {
    SURV_TYPE_FLOAT,
};

typedef struct {
	unsigned int location;
	int count;
	unsigned int type;
	unsigned char normalized;
	size_t offset;
} vertexattrib_t;


#ifdef __cplusplus
extern "C" {
#endif

int survSpawnRenderObject ( renderobject_t*, window_t );
void survDropRenderObject ( window_t, renderobject_t );

// Load vertices to VBO and configure VAO
int survRenderObjectSetData (
int survRenderObjectSetData (
    window_t,
    renderobject_t,
    const void* vertices,
    size_t vertex_size,
    unsigned int vertex_count,
    const unsigned int* indices,
    unsigned int index_count,
    const vertexattrib_t* attribs,
    unsigned int attrib_count,
    enum DrawMode,
    enum Usage
);
int survRenderObjectBind ( window_t window, renderobject_t robject, unsigned int slot );

unsigned int survRenderObjectGetIndexCount ( renderobject_t robject );
unsigned int survRenderObjectGetVertexCount ( renderobject_t robject );
unsigned int survRenderObjectGetDrawMode ( renderobject_t robject );

int survRenderObjectDraw (
int survRenderObjectDraw (
    window_t window,
    renderobject_t robject,
    shaderprogram_t program
);

int survRenderObjectDrawRange (
int survRenderObjectDrawRange (
    window_t window,
    renderobject_t robject,
    shaderprogram_t program,
    unsigned int offset,
    unsigned int count
);

int survRenderObjectDrawInstanced (
    window_t window,
    renderobject_t robject,
    shaderprogram_t program,
	unsigned int instancecount
);

#ifdef __cplusplus
}
#endif
#endif /* SURV_RENDER_OBJECT_H */
