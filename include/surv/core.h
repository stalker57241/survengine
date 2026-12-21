#ifndef SURV_CORE_H
#define SURV_CORE_H

#include "surv/render/common.h"
#include <stdbool.h>

/* Types */

typedef struct {
    double delta;
    window_t rootwin;
    void* ptr;
} Payload;
typedef void (*sceneInit)( Payload* );
typedef void (*sceneTerminate)( Payload* );
typedef void (*sceneUpdate)( Payload* );
typedef void (*sceneRender)( Payload* );

typedef struct {
    void* payload;
    sceneInit init;
    sceneTerminate terminate;
    sceneUpdate update;
    sceneRender render;
} Scene;

/* Functions */

void survLoadScene ( const Scene* );
void survSetExitCode ( int code );
void survStopPlay ( void );
void survSetTitle ( const char _title[64] );

#endif /* SURV_CORE_H */