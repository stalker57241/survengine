#ifndef SURV_RENDERBUFFER_H
#define SURV_RENDERBUFFER_H

#include "surv/common.h"
#include "surv/render/window.h"


enum SurvBufferUsage {
	SURV_BUFFER_USAGE_VERTEX	= 1 << 0,
	SURV_BUFFER_USAGE_UNIFORM	= 1 << 1,
	SURV_BUFFER_USAGE_STORAGE	= 1 << 2,
	SURV_BUFFER_USAGE_INDEX		= 1 << 3,
	SURV_BUFFER_USAGE_INDIRECT	= 1 << 4,
	SURV_BUFFER_USAGE_WRITE		= 1 << 5,
	SURV_BUFFER_USAGE_READ		= 1 << 6,
	SURV_BUFFER_USAGE_TRANSFER_SRC	= 1 << 7,
	SURV_BUFFER_USAGE_TRANSFER_DST	= 1 << 8,
	SURV_BUFFER_USAGE_TRANSFER	= (SURV_BUFFER_USAGE_TRANSFER_SRC | SURV_BUFFER_USAGE_TRANSFER_DST),
};

typedef struct SurvVertexBuffer SurvVertexBuffer;

int survRBufferCreate(SurvVertexBuffer** out, usize capacity, enum SurvBufferUsage);
int survRBufferDestroy(SurvVertexBuffer** pbuffer);
int survRBufferWrite(SurvVertexBuffer* buffer, const void* data, usize offset, usize size);
int survRBufferRead(SurvVertexBuffer* buffer, void* data, usize offset, usize size);

#endif /* SURV_RENDERBUFFER_H */