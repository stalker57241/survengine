#ifndef SHADER_H
#define SHADER_H

#include "surv/render/shader.h"
#include "surv/render/window.h"

#ifdef __cplusplus
extern "C" {
#endif

int setShaderVertex(Window* window, const char* spir_v_shader);
int setShaderFragment(Window* window, const char* spir_v_shader);

#ifdef __cplusplus
}
#endif

#endif /* SHADER_H */