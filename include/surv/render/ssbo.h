#ifndef SURV_RENDER_SSBO_H
#define SURV_RENDER_SSBO_H

/* MACRO DEFINITIONS */
#define SSBO_MAX 32

/* Headers */
    /* STD */
#include <stddef.h>

    /* Libraries */
#include "surv/render/common.h"

/* Types */
typedef unsigned int ssbo_t;

/* Functions */


int survSpawnSSBO ( ssbo_t*, window_t );
void survDropSSBO ( window_t, ssbo_t );

#endif /* SURV_RENDER_SSBO_H */
