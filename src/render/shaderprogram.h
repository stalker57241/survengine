#ifndef SHADERPROGRAM_H
#define SHADERPROGRAM_H

#include "surv/render/shaderprogram.h"

enum UniformType {
    UNI_INT, UNI_FLOAT,
    UNI_VEC2, UNI_VEC3, UNI_VEC4,
    UNI_MAT3, UNI_MAT4,
};

unsigned int	getProgramId ( shaderprogram_t );
void		spUseProgram ( window_t, shaderprogram_t );

#endif /* SHADERPROGRAM_H */