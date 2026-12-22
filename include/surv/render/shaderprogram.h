#ifndef SURV_SHADERPROGRAM_H
#define SURV_SHADERPROGRAM_H

#include "surv/render/common.h"
typedef unsigned int shaderprogram_t;

#define SHADERPROGRAM_MAX 1024

#ifdef __cplusplus
extern "C" {
#endif

shaderprogram_t survCreateProgramFrom ( window_t, unsigned int shadercount, ... );
void survDestroyProgram ( window_t, shaderprogram_t );

// Scalars
void survSpSetInt   ( window_t window, shaderprogram_t program, const char* name, int value );
void survSpSetFloat ( window_t window, shaderprogram_t program, const char* name, float value );

// Vectors
void survSpSetVec2  ( window_t window, shaderprogram_t program, const char* name, const float* vec2 );
void survSpSetVec3  ( window_t window, shaderprogram_t program, const char* name, const float* vec3 );
void survSpSetVec4  ( window_t window, shaderprogram_t program, const char* name, const float* vec4 );

// Matrices
void survSpSetMat3  ( window_t window, shaderprogram_t program, const char* name, const float* mat3 );
void survSpSetMat4  ( window_t window, shaderprogram_t program, const char* name, const float* mat4 );

#ifdef __cplusplus
}
#endif
#endif /* SURV_SHADERPROGRAM_H */