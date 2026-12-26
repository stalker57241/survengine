#include <stdlib.h>
#include <string.h>
#include <vulkan/vulkan_core.h>
#include <wchar.h>
#include "buffer.h"
#include "render.h"

#include "window.h"
#include "surv/common.h"
#include "surv/render/vma.h"
#include "surv/render/window.h"

static const VkBufferCreateInfo BUFFER_CREATE_INFO = {
    .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
    .usage = 0,
};
static const VmaAllocationCreateInfo ALLOCATION_CREATE_INFO = {
    .usage = VMA_MEMORY_USAGE_AUTO,
    .flags = 0,
};

static VmaAllocationCreateFlagBits vbUsageGetFlags(enum SurvBufferUsage usage) {
    VmaAllocationCreateFlagBits bits = 0;
    if (usage & SURV_BUFFER_USAGE_READ)         bits |= VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT;
    else if (usage & SURV_BUFFER_USAGE_WRITE)   bits |= VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT;
    return bits;
}

static  VkBufferUsageFlags getBufferRole( enum SurvBufferUsage usage ) {
    VkBufferUsageFlags bits = 0;
    if (usage & SURV_BUFFER_USAGE_VERTEX)       bits |= VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    if (usage & SURV_BUFFER_USAGE_UNIFORM)      bits |= VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
    if (usage & SURV_BUFFER_USAGE_STORAGE)      bits |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    if (usage & SURV_BUFFER_USAGE_INDEX)        bits |= VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
    if (usage & SURV_BUFFER_USAGE_INDIRECT)     bits |= VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT;
    if (usage & SURV_BUFFER_USAGE_TRANSFER_SRC) bits |= VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    if (usage & SURV_BUFFER_USAGE_TRANSFER_DST) bits |= VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    return bits;
}

int survRBufferCreate(SurvVertexBuffer** out, usize size, enum SurvBufferUsage usage) {
    if (out == NULL || size == 0 || usage == 0) return FAIL;
    VkBufferCreateInfo bci = BUFFER_CREATE_INFO;
    bci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    bci.usage |= getBufferRole ( usage );
    bci.size = size;

    VmaAllocationCreateInfo alloc_info = ALLOCATION_CREATE_INFO;
    alloc_info.flags |= vbUsageGetFlags ( usage );
    if (usage & (SURV_BUFFER_USAGE_READ | SURV_BUFFER_USAGE_WRITE))
        alloc_info.flags |= VMA_ALLOCATION_CREATE_MAPPED_BIT;

    SurvVertexBuffer* buffer = calloc(1, sizeof(SurvVertexBuffer));
    if (!buffer) return FAIL;

    if (vmaCreateBuffer(
        getRenderEngine()->allocator,
        &bci,
        &alloc_info,
        &buffer->buffer, 
        &buffer->allocation,
        &buffer->info
    ) != VK_SUCCESS) {
        free(buffer);
        return FAIL;
    }
    buffer->capacity = size;
    *out = buffer;
    return OK;
}

int survRBufferDestroy(SurvVertexBuffer** pbuffer) {
    if (pbuffer == NULL || *pbuffer == NULL) return FAIL;
    SurvVertexBuffer* buffer = *pbuffer;
    vmaDestroyBuffer(getRenderEngine()->allocator, buffer->buffer, buffer->allocation);
    free(buffer);
    *pbuffer = NULL;
    return OK;
}

int survRBufferWrite(SurvVertexBuffer* buffer, const void* data, usize offset, usize size) {
    if (buffer == NULL || data == NULL || size == 0) return FAIL; 
    if (offset + size > buffer->capacity) return FAIL;
    if (buffer->info.pMappedData == NULL) return FAIL;
    
    u8* dst = (u8*) buffer->info.pMappedData + offset;
    memcpy(dst, data, size);

    if (vmaFlushAllocation(
        getRenderEngine()->allocator,
        buffer->allocation,
        offset,
        size
    ) != VK_SUCCESS) return FAIL;
    return OK;
}
int survRBufferRead(SurvVertexBuffer* buffer, void* data, usize offset, usize size) {
    if (buffer == NULL || data == NULL || size == 0) return FAIL; 
    if (offset + size > buffer->capacity) return FAIL;
    if (buffer->info.pMappedData == NULL) return FAIL;


    if (vmaInvalidateAllocation(
        getRenderEngine()->allocator,
        buffer->allocation,
        offset,
        size
    ) != VK_SUCCESS) return FAIL;
    u8* src = (u8*) buffer->info.pMappedData + offset;
    memcpy(data, src, size);
    return OK;
}