/* STD */
#include <stddef.h>

/* Local */
#include "surv/render/common.h"
#include "ssbo.h"

/* Libraries */
#include "glad/gl.h"

#include "surv/render/window.h"
#include "surv/render/ssbo.h"


static GLuint ssbos[SSBO_MAX * WINDOW_MAX] = { 0 };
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

/* ENGINE */

GLuint getSSBOReal ( ssbo_t ssbo ) {
    if (ssbo == 0 || ssbo > SSBO_MAX * WINDOW_MAX ) return 0;
    return ssbos [ ssbo - 1];
}
