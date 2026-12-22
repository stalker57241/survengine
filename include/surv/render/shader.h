#ifndef SURV_SHADER_H
#define SURV_SHADER_H

#include "surv/render/common.h"
typedef unsigned int shader_t;
enum ShaderType {
    SHADER_TYPE_VERTEX,
    SHADER_TYPE_FRAGMENT,
    SHADER_TYPE_MAX,
};

#define SHADER_MAX 1024

#ifdef __cplusplus
extern "C" {
#endif

shader_t survReadShader ( window_t, const char*, enum ShaderType type );
void survDestroyShader ( window_t, shader_t );

#ifdef __cplusplus
}
#endif

#endif /* SURV_SHADER_H */