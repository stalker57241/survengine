#include <stddef.h>
#include <stdbool.h>

#include "render.h"
#include "renderobject.h"
#include "shaderprogram.h"

#include "glad/gl.h"
#include "surv/common.h"
#include "surv/render/common.h"
#include "surv/render/window.h"
#include "surv/render/renderobject.h"

enum UniformType {
    UNI_INT, UNI_FLOAT,
    UNI_VEC2, UNI_VEC3, UNI_VEC4,
    UNI_MAT3, UNI_MAT4,
};

static GLuint vbos[RENDER_OBJECT_MAX * WINDOW_MAX] = { 0 };
static GLuint vaos[RENDER_OBJECT_MAX * WINDOW_MAX] = { 0 };
static GLuint ebos[RENDER_OBJECT_MAX * WINDOW_MAX] = { 0 };
static GLenum draw_modes[RENDER_OBJECT_MAX * WINDOW_MAX] = { 0 };

static unsigned int vertex_counts[RENDER_OBJECT_MAX * WINDOW_MAX] = { 0 };
static unsigned int index_counts[RENDER_OBJECT_MAX * WINDOW_MAX] = { 0 };
static unsigned int robj_last[WINDOW_MAX] = {
    RENDER_OBJECT_MAX * 0,
    RENDER_OBJECT_MAX * 1,
    RENDER_OBJECT_MAX * 2,
    RENDER_OBJECT_MAX * 3,
    RENDER_OBJECT_MAX * 4,
    RENDER_OBJECT_MAX * 5,
    RENDER_OBJECT_MAX * 6,
    RENDER_OBJECT_MAX * 7,
    RENDER_OBJECT_MAX * 8,
    RENDER_OBJECT_MAX * 9,
    RENDER_OBJECT_MAX * 10,
    RENDER_OBJECT_MAX * 11,
    RENDER_OBJECT_MAX * 12,
    RENDER_OBJECT_MAX * 13,
    RENDER_OBJECT_MAX * 14,
    RENDER_OBJECT_MAX * 15,
};
static unsigned int gapcount[WINDOW_MAX] = { 0 };

static unsigned int getUsage ( enum Usage usage ) {
    switch ( usage ) {
    default:
    case SURV_USAGE_STATIC_DRAW:    return GL_STATIC_DRAW;
    case SURV_USAGE_DYNAMIC_DRAW:   return GL_DYNAMIC_DRAW;
    }
}
static unsigned int getType ( enum Type type ) {
    switch (type)
    {
    default:
    case SURV_TYPE_FLOAT: return GL_FLOAT;
    
    }
}

static GLenum getDrawMode ( enum DrawMode mode ) {
    switch ( mode ) {
        default:
        case SURV_DRAW_TRIANGLES:      return GL_TRIANGLES;
        case SURV_DRAW_TRIANGLE_STRIP: return GL_TRIANGLE_STRIP;
        case SURV_DRAW_TRIANGLE_FAN:   return GL_TRIANGLE_FAN;
        case SURV_DRAW_LINES:          return GL_LINES;
        case SURV_DRAW_LINE_STRIP:     return GL_LINE_STRIP;
        case SURV_DRAW_POINTS:         return GL_POINTS;
    }
}

int srvSpawnRenderObject ( renderobject_t* robject, window_t window ) {
    if ( !robject || window >= WINDOW_MAX ) return FAIL;

    GladGLContext* gl = NULL;
    if ( windowGetContext ( &gl, window ) == FAIL ) return FAIL;
    
    unsigned int start = RENDER_OBJECT_MAX * window;
    unsigned int idx = 0;
    int found_gap = 0;

    if ( gapcount[window] > 0 ) {
        for ( unsigned int i = 0; i < robj_last[window] - start; i++ ) {
            if ( vaos[start + i] == 0 ) {
                idx = start + i;
                found_gap = 1;
                break;
            }
        }
    }
    if ( !found_gap ) {
        if ( robj_last[window] >= RENDER_OBJECT_MAX * ( window + 1 ) ) return FAIL;
        idx = robj_last[window];
    }
    gl->GenVertexArrays ( 1, &vaos [idx] );
    gl->GenBuffers ( 1, &vbos [idx] );

    if (vaos[idx] == 0 || vbos[idx] == 0) {
        if ( vaos[idx] != 0) gl->DeleteVertexArrays ( 1, &vaos[idx] );
        if ( vbos[idx] != 0) gl->DeleteBuffers ( 1, &vbos[idx] );
        
        vaos[idx] = 0;
        vbos[idx] = 0;

        return FAIL;
    }

    if ( !found_gap ) robj_last[window]++;
    else gapcount[window]--;

    *robject = idx + 1;
    return OK;
}
void srvDropRenderObject ( window_t window, renderobject_t robject ) {
    if ( window >= WINDOW_MAX || robject <= RENDER_OBJECT_MAX * window || robject > RENDER_OBJECT_MAX * ( window + 1 ) ) return;

    GladGLContext* gl = NULL;
    if (windowGetContext ( &gl, window ) == FAIL) return;
    if ( vaos[robject - 1] == 0 ) return;

    gl->DeleteBuffers ( 1, &vbos[robject - 1] );
    gl->DeleteVertexArrays ( 1, &vaos[robject - 1] );
    if ( ebos [robject - 1] != 0 ) {
        gl->DeleteBuffers ( 1, &ebos [robject - 1] );
        ebos [robject - 1] = 0;
    }
    vbos [robject - 1] = 0;
    vaos [robject - 1] = 0;
    
    vertex_counts [robject - 1] = 0;
    index_counts [robject - 1] = 0;
    draw_modes [robject - 1] = 0;

    gapcount[window]++;
}
int srvRenderObjectSetData (
    window_t window,
    renderobject_t robject,
    const void* vertices,
    size_t vertex_size,
    unsigned int vertex_count,
    const unsigned int* indices,
    unsigned int index_count,
    const vertexattrib_t* attribs,
    unsigned int attrib_count,
    enum DrawMode mode,
    enum Usage usage
) {
    if (window >= WINDOW_MAX ||
        robject <= RENDER_OBJECT_MAX * window ||
        robject > RENDER_OBJECT_MAX * ( window + 1 )
    ) return FAIL;

    if (!vertices ||
        vertex_size == 0 ||
        vertex_count == 0 ||
        !attribs ||
        attrib_count == 0
    ) return FAIL;

    if ( ( indices == NULL ) != ( index_count == 0 )) return FAIL;

    unsigned int u = getUsage ( usage );
    GLenum dm = getDrawMode ( mode );
    renderobject_t idx = robject - 1;
    if ( vaos[idx] == 0 || vbos[idx] == 0 ) return FAIL;

    GladGLContext* gl = NULL;
    if ( windowGetContext ( &gl, window ) == FAIL ) return FAIL;

    gl->BindVertexArray ( vaos[idx] );
    
    gl->BindBuffer ( GL_ARRAY_BUFFER, vbos[idx] );
    gl->BufferData ( GL_ARRAY_BUFFER, (GLsizeiptr)( vertex_size * vertex_count ), vertices, u );

    if ( indices != NULL ) {
        if ( ebos[idx] == 0) gl->GenBuffers ( 1, &ebos[idx] );
        gl->BindBuffer ( GL_ELEMENT_ARRAY_BUFFER, ebos[idx ]);
        gl->BufferData ( GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)( sizeof ( unsigned int ) * index_count), indices, u );
        index_counts[idx] = index_count;
    } else {
        if ( ebos[idx] != 0 ) {
            gl->DeleteBuffers ( 1, &ebos[idx] );
            ebos [idx] = 0;
        }
        index_counts[idx] = 0;
    }
    draw_modes[idx] = dm;

    for ( unsigned int i = 0; i < attrib_count; i++ ) {
        gl->EnableVertexAttribArray ( attribs[i].location );
        gl->VertexAttribPointer (
            attribs[i].location,
            attribs[i].count,
            getType ( attribs[i].type ),
            attribs[i].normalized == true ? GL_TRUE : GL_FALSE,
            (GLsizei)vertex_size,
            (const void*)attribs[i].offset
        );
    }

    gl->BindVertexArray ( 0 );
    gl->BindBuffer ( GL_ARRAY_BUFFER, 0 );
    if ( indices != NULL ) gl->BindBuffer ( GL_ELEMENT_ARRAY_BUFFER, 0 );

    vertex_counts[idx] = vertex_count;

    return OK;
}
unsigned int srvRenderObjectGetDrawMode ( renderobject_t robject ) {
    if ( robject == 0 || robject > RENDER_OBJECT_MAX * WINDOW_MAX ) return GL_TRIANGLES;
    return draw_modes[robject - 1];
}

unsigned int srvRenderObjectGetVertexCount ( renderobject_t robject ) {
    if ( robject == 0 || robject > RENDER_OBJECT_MAX * WINDOW_MAX ) return 0;
    return vertex_counts[robject - 1];
}

unsigned int srvRenderObjectGetIndexCount ( renderobject_t robject ) {
    if ( robject == 0 || robject > RENDER_OBJECT_MAX * WINDOW_MAX ) return 0;
    return index_counts[robject - 1];
}

int srvRenderObjectDraw (
    window_t window,
    renderobject_t robject,
    shaderprogram_t program
) {
    if ( window >= WINDOW_MAX ||
         robject <= RENDER_OBJECT_MAX * window ||
         robject > RENDER_OBJECT_MAX * ( window + 1 ) ||
         program <= SHADERPROGRAM_MAX * window ||
         program > SHADERPROGRAM_MAX * ( window + 1 )
    ) return FAIL;
    
    renderobject_t idx = robject - 1;
    GLuint vao = vaos[idx];
    GLuint prog_id = getProgramId ( program );

    if ( vao == 0 || prog_id == 0 ) return FAIL;

    GladGLContext* gl = NULL;
    if ( windowGetContext ( &gl, window ) == FAIL ) return FAIL;

    
    spUseProgram ( window, program );
    gl->BindVertexArray ( vao );
    int status = OK;
    if ( index_counts[idx] > 0 )        gl->DrawElements ( draw_modes[idx], (GLsizei)index_counts[idx], GL_UNSIGNED_INT, NULL );
    else if ( vertex_counts[idx] > 0 )  gl->DrawArrays ( draw_modes[idx], 0, (GLsizei)vertex_counts[idx] );
    else status = FAIL;

    gl->BindVertexArray ( 0 );
    return status;
}

int srvRenderObjectDrawRange (
    window_t window,
    renderobject_t robject,
    shaderprogram_t program,
    unsigned int offset,
    unsigned int count
) {
    if ( count == 0 ||
         window >= WINDOW_MAX ||
         robject <= RENDER_OBJECT_MAX * window ||
         robject > RENDER_OBJECT_MAX * ( window + 1 ) ||
         program <= SHADERPROGRAM_MAX * window ||
         program > SHADERPROGRAM_MAX * ( window + 1 )
    ) return FAIL;

    renderobject_t idx = robject - 1;
    GLuint vao = vaos[idx];
    GLuint prog_id = getProgramId ( program );

    if ( vao == 0 || prog_id == 0 ) return FAIL;

    GladGLContext* gl = NULL;
    if ( windowGetContext ( &gl, window ) == FAIL ) return FAIL;

    spUseProgram ( window, program );

    
    gl->BindVertexArray ( vao );
    int status = OK;
    if ( index_counts[idx] > 0 ) {
        if (offset > index_counts[idx] || count > index_counts[idx] - offset ) status = FAIL;
        else gl->DrawElements (
            draw_modes[idx],
            (GLsizei)count,
            GL_UNSIGNED_INT,
            (const void*)( (size_t)offset * sizeof ( unsigned int ) )
        );
    } else if ( vertex_counts[idx] > 0 ) {
        if (offset > vertex_counts[idx] || count > vertex_counts[idx] - offset ) status = FAIL;
        else gl->DrawArrays ( draw_modes[idx], (GLint)offset, (GLsizei)count );
    } else status = FAIL;

    gl->BindVertexArray ( 0 );
    return status;
}

static GLint getUniformLoc ( GladGLContext* gl, window_t window, shaderprogram_t program, const char* name ) {
    if ( !name || program <= SHADERPROGRAM_MAX * window || program > SHADERPROGRAM_MAX * ( window + 1 ) ) {
        return -1;
    }
    unsigned int id = getProgramId ( program );
    if ( id == 0 ) return -1;

    spUseProgram ( window, program );
    return gl->GetUniformLocation ( id, name );
}
static void setUniform ( window_t window, shaderprogram_t program, const char* name, enum UniformType type, const void* data ) {
    if ( !name || !data || program <= SHADERPROGRAM_MAX * window || program > SHADERPROGRAM_MAX * ( window + 1 ) ) {
        return;
    }

    unsigned int id = getProgramId ( program );
    if ( id == 0 ) return;

    GladGLContext* gl = NULL;
    if ( windowGetContext ( &gl, window ) == FAIL ) return;

    spUseProgram ( window, program );
    GLint loc = gl->GetUniformLocation ( id, name );
    if ( loc == -1 ) return;

    switch ( type ) {
    case UNI_INT:   gl->Uniform1i ( loc, *(const int*)data ); break;
    case UNI_FLOAT: gl->Uniform1f ( loc, *(const float*)data ); break;
    case UNI_VEC2:  gl->Uniform2fv ( loc, 1, (const float*)data ); break;
    case UNI_VEC3:  gl->Uniform3fv ( loc, 1, (const float*)data ); break;
    case UNI_VEC4:  gl->Uniform4fv ( loc, 1, (const float*)data ); break;
    case UNI_MAT3:  gl->UniformMatrix3fv ( loc, 1, GL_FALSE, (const float*)data ); break;
    case UNI_MAT4:  gl->UniformMatrix4fv ( loc, 1, GL_FALSE, (const float*)data ); break;
    }
}

void spSetInt   ( window_t window, shaderprogram_t program, const char* name, int value )           { setUniform ( window, program, name, UNI_INT, &value);     };
void spSetFloat ( window_t window, shaderprogram_t program, const char* name, float value )         { setUniform ( window, program, name, UNI_FLOAT, &value);   };
void spSetVec2  ( window_t window, shaderprogram_t program, const char* name, const float* value )  { setUniform ( window, program, name, UNI_VEC2, value);    };
void spSetVec3  ( window_t window, shaderprogram_t program, const char* name, const float* value )  { setUniform ( window, program, name, UNI_VEC3, value);    };
void spSetVec4  ( window_t window, shaderprogram_t program, const char* name, const float* value )  { setUniform ( window, program, name, UNI_VEC4, value);    };
void spSetMat3  ( window_t window, shaderprogram_t program, const char* name, const float* value )  { setUniform ( window, program, name, UNI_MAT3, value);    };
void spSetMat4  ( window_t window, shaderprogram_t program, const char* name, const float* value )  { setUniform ( window, program, name, UNI_MAT4, value);    };

/* ENGINE */

unsigned int getRenderObjectVao ( renderobject_t robject ) {
    if ( robject == 0 || robject > RENDER_OBJECT_MAX * WINDOW_MAX ) return 0;
    return vaos[robject - 1];
}

unsigned int getRenderObjectVbo ( renderobject_t robject ) {
    if ( robject == 0 || robject > RENDER_OBJECT_MAX * WINDOW_MAX ) return 0;
    return vbos[robject - 1];
}

unsigned int getRenderObjectEbo ( renderobject_t robject ) {
    if ( robject == 0 || robject > RENDER_OBJECT_MAX * WINDOW_MAX ) return 0;
    return ebos[robject - 1];
}
