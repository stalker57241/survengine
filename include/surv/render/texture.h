#ifndef SURV_RENDER_TEXTURE_H
#define SURV_RENDER_TEXTURE_H

#include "surv/common.h"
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

int  srvSpawnTextureFromFile ( texture_t* texture, window_t window, const char* path, enum TextureFilter filter, enum TextureWrap wrap );
void srvDropTexture          ( window_t window, texture_t texture );
int  srvTextureBind          ( window_t window, texture_t texture, unsigned int slot );

unsigned int srvTextureGetWidth  ( texture_t texture );
unsigned int srvTextureGetHeight ( texture_t texture );


#endif /* SURV_RENDER_TEXTURE_H */