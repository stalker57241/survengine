/* STD */
#include <stddef.h>

/* Local */
#include "surv/render/common.h"
#include "ssbo.h"
#include "util.h"
#include "render.h"

/* Libraries */
#include "glad/gl.h"

#include "surv/common.h"
#include "surv/render/window.h"
#include "surv/render/renderobject.h"
#include "surv/render/ssbo.h"


static GLuint ssbos[SSBO_MAX * WINDOW_MAX] = { 0 };
static size_t ssbo_sizes[SSBO_MAX * WINDOW_MAX] = { 0 };
static unsigned int gapcount[WINDOW_MAX] = { 0 };
static unsigned int ssbo_last[WINDOW_MAX] = {
    SSBO_MAX * 0,
    SSBO_MAX * 1,
    SSBO_MAX * 2,
    SSBO_MAX * 3,
    SSBO_MAX * 4,
    SSBO_MAX * 5,
    SSBO_MAX * 6,
    SSBO_MAX * 7,
    SSBO_MAX * 8,
    SSBO_MAX * 9,
    SSBO_MAX * 10,
    SSBO_MAX * 11,
    SSBO_MAX * 12,
    SSBO_MAX * 13,
    SSBO_MAX * 14,
    SSBO_MAX * 15,
};

int survSpawnSSBO ( ssbo_t* ssbo, window_t window ) {
    if ( !ssbo || window >= WINDOW_MAX ) return FAIL;

    GladGLContext* gl = NULL;
    if ( windowGetContext(&gl, window ) == FAIL ) return FAIL;

    unsigned int start = SSBO_MAX * window;
    unsigned int idx = 0;
    int found_gap = 0;
    
    if ( gapcount [ window ] > 0 ) {
        for ( unsigned int i = 0; i < ssbo_last[window] - start; i++ ) {
            if ( ssbos[start + i] == 0 ) {
                idx = start + i;
                found_gap = 1;
                break;
            }
        }
    }
    if ( !found_gap ) {
        if ( ssbo_last[window] >= SSBO_MAX * ( window + 1 ) ) return FAIL;
        idx = ssbo_last[window];
    }

    gl->GenBuffers ( 1, &ssbos[idx] );
    if ( ssbos[idx] == 0 ) {
        return FAIL;
    }

    if ( !found_gap ) ssbo_last[window] ++;
    else gapcount[window] --;

    *ssbo = idx + 1;
    return OK;
}
void survDropSSBO ( window_t window, ssbo_t ssbo ) {
    if ( window >= WINDOW_MAX || ssbo <= SSBO_MAX * window || ssbo > SSBO_MAX * ( window + 1 ) ) return;

    GladGLContext* gl = NULL;
    if ( windowGetContext(&gl, window ) == FAIL ) return;
    if ( ssbos[ssbo - 1] == 0 ) return;
    gl->DeleteBuffers ( 1, &ssbos[ssbo - 1] );

    ssbos[ssbo - 1] = 0;
    
    ssbo_sizes[ssbo - 1] = 0;
    gapcount[window] ++;
}

int survSSBOSetData(
    window_t window,
    ssbo_t ssbo,
    size_t size,
    const void* data,
    enum Usage usage
) {
    if (window >= WINDOW_MAX ||
        ssbo <= SSBO_MAX * window ||
        ssbo > SSBO_MAX * ( window + 1 )
    ) return FAIL;
    
    GladGLContext* gl = NULL;
    if ( windowGetContext(&gl, window ) == FAIL ) return FAIL;
    
    if ( data == NULL || size == 0 ) return FAIL;

    ssbo_t idx = ssbo - 1;
    if ( ssbos[idx] == 0 ) return FAIL;

    gl->BindBuffer ( GL_SHADER_STORAGE_BUFFER, ssbos[idx] );
    gl->BufferData ( GL_SHADER_STORAGE_BUFFER, size, data, getUsage( usage ) );
    gl->BindBuffer ( GL_SHADER_STORAGE_BUFFER, 0 );

    ssbo_sizes[idx] = size;

    return OK;
}

int survSSBOSetSubData (
    window_t window,
    ssbo_t ssbo,
    size_t offset,
    size_t size,
    const void* data
) {
    if (window >= WINDOW_MAX ||
        ssbo <= SSBO_MAX * window ||
        ssbo > SSBO_MAX * ( window + 1 ) ||
        data == NULL ||
        size == 0
    ) return FAIL;

    ssbo_t idx = ssbo - 1;
    if ( ssbos[idx] == 0 ) return FAIL;
    if ( offset > ssbo_sizes[idx] || size > ssbo_sizes[idx] - offset ) return FAIL;

    GladGLContext* gl = NULL;
    if ( windowGetContext ( &gl, window ) == FAIL ) return FAIL;

    gl->BindBuffer ( GL_SHADER_STORAGE_BUFFER, ssbos[idx] );
    gl->BufferSubData ( GL_SHADER_STORAGE_BUFFER, offset, size, data );
    gl->BindBuffer ( GL_SHADER_STORAGE_BUFFER, 0 );
    
    return OK;
}

int survSSBOBind(
    window_t window,
    ssbo_t ssbo,
    unsigned int slot
) {
    if (window >= WINDOW_MAX ||
        ssbo <= SSBO_MAX * window ||
        ssbo > SSBO_MAX * ( window + 1 )
    ) return FAIL;
    
    GladGLContext* gl = NULL;
    if ( windowGetContext(&gl, window ) == FAIL ) return FAIL;
    
    ssbo_t idx = ssbo - 1;
    if ( ssbos[idx] == 0 ) return FAIL;
    
    gl->BindBufferBase ( GL_SHADER_STORAGE_BUFFER, slot, ssbos[idx] );
    
    return OK;
}

/* ENGINE */

GLuint getSSBOReal ( ssbo_t ssbo ) {
    if (ssbo == 0 || ssbo > SSBO_MAX * WINDOW_MAX ) return 0;
    return ssbos [ ssbo - 1];
}
