#include <stddef.h>
#include <stdlib.h>
#include <stdbool.h>

#include "render.h"
#include "texture.h"
#include "window.h"
#include "ssbo.h"

#include "stb/image.h"

#include "surv/common.h"

#include "surv/render/texture.h"
#include "surv/render/ssbo.h"

static int survGetTexture(const char* file_name, SurvTexture* ptexture, u8** buffer) {
    if (!buffer) return FAIL;
    int width, height, channels;
    *buffer = stbi_load(file_name, &width, &height, &channels, STBI_rgb_alpha);

    if (*buffer == NULL)
        return FAIL;

    usize size = (usize)width * height * 4;

    ptexture->width = width;
    ptexture->height = height;
    ptexture->channels = channels;
    ptexture->size = size;

    return OK;
};

static int uploadTexture(VkBuffer src, const SurvTexture* texture) {
    RenderEngine* engine = getRenderEngine();
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    VkFence fence = VK_NULL_HANDLE;
    int result = FAIL;

    VkCommandBufferAllocateInfo cmd_info = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool = engine->cmd_pool,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = 1
    };
    if (vkAllocateCommandBuffers(engine->device, &cmd_info, &cmd) != VK_SUCCESS)
        return FAIL;

    VkFenceCreateInfo fence_info = {
        .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO
    };
    if (vkCreateFence(engine->device, &fence_info, NULL, &fence) != VK_SUCCESS)
        goto cleanup;

    VkCommandBufferBeginInfo begin_info = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT
    };
    if (vkBeginCommandBuffer(cmd, &begin_info) != VK_SUCCESS)
        goto cleanup;

    cmdPipelineBarrier2(
        cmd,
        texture->image,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL
    );

    VkBufferImageCopy region = {
        .bufferOffset = 0,
        .bufferRowLength = 0,
        .bufferImageHeight = 0,
        .imageSubresource = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .mipLevel = 0,
            .baseArrayLayer = 0,
            .layerCount = 1
        },
        .imageOffset = {0, 0, 0},
        .imageExtent = {(u32)texture->width, (u32)texture->height, 1}
    };
    vkCmdCopyBufferToImage(
        cmd,
        src,
        texture->image,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        1,
        &region
    );

    cmdPipelineBarrier2(
        cmd,
        texture->image,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
    );

    if (vkEndCommandBuffer(cmd) != VK_SUCCESS)
        goto cleanup;

    if (queueSubmit2(
        engine->graphic_queue,
        cmd,
        VK_NULL_HANDLE,
        VK_NULL_HANDLE,
        fence
    ) != VK_SUCCESS) goto cleanup;

    if (vkWaitForFences(engine->device, 1, &fence, VK_TRUE, UINT64_MAX) != VK_SUCCESS) {
        vkDeviceWaitIdle(engine->device);
        goto cleanup;
    }

    result = OK;

cleanup:
    vkDestroyFence(engine->device, fence, NULL);
    vkFreeCommandBuffers(engine->device, engine->cmd_pool, 1, &cmd);
    return result;
}

int survRSpawnTexture(Window* window, const char* file_name, SurvTexture** ptexture) {
    if (window == NULL || file_name == NULL || ptexture == NULL)
        return FAIL;
    SurvTexture* texture = calloc(1, sizeof(SurvTexture));
    if (texture == NULL)
        return FAIL;

    u8* buffer = NULL;
    if (survGetTexture(file_name, texture, &buffer) != OK) {
        free(texture);
        return FAIL;
    }

    SurvAllocation src = NULL;
    if (survGSrcMalloc(window, texture->size, &src) != OK) {
        stbi_image_free(buffer);
        free(texture);
        return FAIL;
    }
    survGMemCpy(src, buffer, texture->size);
    stbi_image_free(buffer);

    if (survGImageMalloc(window, texture) != OK) {
        survGFree(src);
        free(texture);
        return FAIL;
    }
    
    int res = uploadTexture(src->buffer, texture);
    survGFree(src);
    if (res != OK) {
        survGImageFree(texture);
        free(texture);
        return FAIL;
    }

    *ptexture = texture;
    return OK;
}

void survRDestroyTexture(SurvTexture** ptexture) {
    survGImageFree(*ptexture);
    free(*ptexture);
    *ptexture = NULL;
}