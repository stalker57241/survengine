#ifndef SURV_RENDER_TEXTURE_H
#define SURV_RENDER_TEXTURE_H

#include "surv/render/window.h"

#define TEXTURE_MAX 256


typedef unsigned int texture_t;

enum TextureFilter {
    SURV_FILTER_NEAREST,
    SURV_FILTER_LINEAR,
};

enum TextureWrap {
    SURV_WRAP_REPEAT,
    SURV_WRAP_CLAMP_TO_EDGE,
};

#ifdef __cplusplus
extern "C" {
#endif

int  survSpawnTextureFromFile ( texture_t* texture, window_t window, const char* path, enum TextureFilter filter, enum TextureWrap wrap );
void survDropTexture          ( window_t window, texture_t texture );
int  survTextureBind          ( window_t window, texture_t texture, unsigned int slot );

unsigned int survTextureGetWidth  ( texture_t texture );
unsigned int survTextureGetHeight ( texture_t texture );
unsigned int survTextureGetWidth  ( texture_t texture );
unsigned int survTextureGetHeight ( texture_t texture );

#ifdef __cplusplus
}
#endif

#endif /* SURV_RENDER_TEXTURE_H */