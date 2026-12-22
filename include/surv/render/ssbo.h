#ifndef SURV_RENDER_SSBO_H
#define SURV_RENDER_SSBO_H

/* MACRO DEFINITIONS */
#define SSBO_MAX 32

/* Headers */
    /* STD */
#include <stddef.h>

    /* Libraries */
#include "surv/render/renderobject.h"
#include "surv/render/common.h"

/* Types */
typedef unsigned int ssbo_t;

/* Functions */

int survSpawnSSBO ( ssbo_t*, window_t );
void survDropSSBO ( window_t, ssbo_t );

int survSSBOSetData ( window_t, ssbo_t, size_t, const void*, enum Usage );
int survSSBOSetSubData ( window_t, ssbo_t, size_t offset, size_t size, const void* );

int survSSBOBind( window_t window, ssbo_t ssbo, unsigned int slot );
#endif /* SURV_RENDER_SSBO_H */
