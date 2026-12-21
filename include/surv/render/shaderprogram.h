#ifndef SURV_SHADERPROGRAM_H
#define SURV_SHADERPROGRAM_H

#include "surv/render/common.h"
typedef unsigned int shaderprogram_t;

#define SHADERPROGRAM_MAX 1024

shaderprogram_t srvCreateProgramFrom ( window_t, unsigned int shadercount, ... );
void srvDestroyProgram ( window_t, shaderprogram_t );

#endif /* SURV_SHADERPROGRAM_H */