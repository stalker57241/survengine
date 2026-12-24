#ifndef SURV_CORE_H
#define SURV_CORE_H

#include "surv/render/common.h"
#include <stdbool.h>

/* Types */
typedef size_t   usize;
typedef uint8_t  u8;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t   i8;
typedef int16_t  i16;
typedef int32_t  i32;
typedef int64_t  i64;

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

#ifdef __cplusplus
extern "C" {
#endif
void survLoadScene ( const Scene* );
void survSetExitCode ( int code );
void survStopPlay ( void );
void survSetTitle ( const char _title[64] );

#ifdef __cplusplus
}
#endif
#endif /* SURV_CORE_H */ 