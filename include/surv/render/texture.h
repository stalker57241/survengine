#ifndef SURV_RENDER_TEXTURE_H
#define SURV_RENDER_TEXTURE_H

#include "surv/render/window.h"

#define TEXTURE_MAX 256


typedef struct SurvTexture SurvTexture;

#ifdef __cplusplus
extern "C" {
#endif

int survRSpawnTexture(Window* window, const char* file_name, SurvTexture** ptexture);
void survRDestroyTexture(SurvTexture** ptexture);
#ifdef __cplusplus
}
#endif

#endif /* SURV_RENDER_TEXTURE_H */