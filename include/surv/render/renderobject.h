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


int srvSpawnRenderObject ( renderobject_t*, window_t );
void srvDropRenderObject ( window_t, renderobject_t );

// Load vertices to VBO and configure VAO
int srvRenderObjectSetData (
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

unsigned int srvRenderObjectGetIndexCount ( renderobject_t robject );
unsigned int srvRenderObjectGetVertexCount ( renderobject_t robject );
unsigned int srvRenderObjectGetDrawMode ( renderobject_t robject );

int srvRenderObjectDraw (
    window_t window,
    renderobject_t robject,
    shaderprogram_t program
);

int srvRenderObjectDrawRange (
    window_t window,
    renderobject_t robject,
    shaderprogram_t program,
    unsigned int offset,
    unsigned int count
);

// Scalars
void spSetInt   ( window_t window, shaderprogram_t program, const char* name, int value );
void spSetFloat ( window_t window, shaderprogram_t program, const char* name, float value );

// Vectors
void spSetVec2  ( window_t window, shaderprogram_t program, const char* name, const float* vec2 );
void spSetVec3  ( window_t window, shaderprogram_t program, const char* name, const float* vec3 );
void spSetVec4  ( window_t window, shaderprogram_t program, const char* name, const float* vec4 );

// Matrices
void spSetMat3  ( window_t window, shaderprogram_t program, const char* name, const float* mat3 );
void spSetMat4  ( window_t window, shaderprogram_t program, const char* name, const float* mat4 );

#endif /* SURV_RENDER_OBJECT_H */
