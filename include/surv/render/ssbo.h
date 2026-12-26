#ifndef SURV_RENDER_SSBO_H
#define SURV_RENDER_SSBO_H

#include "surv/common.h"
#include "surv/render/window.h"
#include "surv/render/texture.h"

/* Types */
typedef struct StorageAllocation StorageAllocation;
typedef StorageAllocation* SurvAllocation;

/* Functions */

#ifdef __cplusplus
extern "C" {
#endif

int survGMalloc(Window* window, usize size, SurvAllocation* pstorage);
void survGFree(SurvAllocation storage);
void survGMemCpy(SurvAllocation storage, void* src, usize size);
int survGSrcMalloc(Window* window, usize size, SurvAllocation* pstorage);
int survGImageMalloc(Window* window, SurvTexture* texture);
void survGImageFree(SurvTexture* texture);

#ifdef __cplusplus
}
#endif

#endif /* SURV_RENDER_SSBO_H */
