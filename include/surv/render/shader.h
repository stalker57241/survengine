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

shader_t srvReadShader ( window_t, const char*, enum ShaderType type );
void srvDestroyShader ( window_t, shader_t );
#endif /* SURV_SHADER_H */