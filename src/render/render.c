/* STD */
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>

#include "render.h"
#include "renderobject.h"
#include "surv/core.h"

#include <vulkan/vulkan.h>
#include <SDL3/SDL_vulkan.h>


/* PUBLIC  */
#include "surv/common.h"
#include "surv/render/window.h"

/* INTERNAL */
#include "window.h"
#include "render.h"


#define NO_FAMILY UINT32_MAX

int initVMA(Window* window) {
    VmaAllocatorCreateInfo allocator_info = {
        .physicalDevice = window->physical_device,
        .device = window->device,
        .instance = window->instance,
        .vulkanApiVersion = VK_API_VERSION_1_4
    };
    if (vmaCreateAllocator(&allocator_info, &window->allocator) != VK_SUCCESS) {
        destroyVulkan(window);
        return FAIL;
    }

    return OK;
}

int allocaImages(Window* window) {
    u32 images_count = 0;
    if (vkGetSwapchainImagesKHR(
        window->device, window->swapchain, &images_count, NULL
    ) != VK_SUCCESS || images_count == 0) goto fail;

    window->image_count      = images_count;
    window->swapchain_images = calloc(images_count, sizeof(VkImage));
    window->image_views      = calloc(images_count, sizeof(VkImageView));
    window->render_done      = calloc(images_count, sizeof(VkSemaphore));
    window->image_ready      = calloc(CMD_BUFFERS, sizeof(VkSemaphore));
    window->in_flight        = calloc(CMD_BUFFERS, sizeof(VkFence));
    if (
        window->swapchain_images == NULL ||
        window->image_views == NULL ||
        window->render_done == NULL ||
        window->image_ready == NULL ||
        window->in_flight == NULL
    ) goto fail;

    if (vkGetSwapchainImagesKHR(window->device, window->swapchain, &images_count, window->swapchain_images) != VK_SUCCESS) {
        goto fail;
    }

    return OK;

    fail:
    destroyVulkan(window);
    return FAIL;
}

int setImageViews(Window* window) {
    usize i = 0;
    while (i < window->image_count) {
        VkImageViewCreateInfo image_view_info = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .pNext = NULL,
            .flags = 0,
            .image = window->swapchain_images[i],
            .viewType = VK_IMAGE_VIEW_TYPE_2D,
            .format = window->format,
            .components = {
                VK_COMPONENT_SWIZZLE_IDENTITY,
                VK_COMPONENT_SWIZZLE_IDENTITY,
                VK_COMPONENT_SWIZZLE_IDENTITY,
                VK_COMPONENT_SWIZZLE_IDENTITY
            },
            .subresourceRange = {
                .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .baseMipLevel = 0,
                .levelCount = 1,
                .baseArrayLayer = 0,
                .layerCount = 1
            }
        };
        VkImageView view = VK_NULL_HANDLE;
        if (vkCreateImageView(window->device, &image_view_info, NULL, &view) != VK_SUCCESS) {
            destroyVulkan(window);
            return FAIL;
        }
        window->image_views[i] = view;
        i++;
    }

    return OK;
}

int setRenderDone(Window* window) {
    VkSemaphoreCreateInfo semaphore_info = {
        .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
        .pNext = NULL,
        .flags = 0
    };

    usize i = 0;
    while (i < window->image_count) {
        VkSemaphore semaphore = VK_NULL_HANDLE;
        if (vkCreateSemaphore(window->device, &semaphore_info, NULL, &semaphore) != VK_SUCCESS) {
            destroyVulkan(window);
            return FAIL;
        }
        window->render_done[i] = semaphore;
        i++;
    }

    return OK;
}

int setImageReady(Window* window) {
    VkSemaphoreCreateInfo semaphore_info = {
        .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
        .pNext = NULL,
        .flags = 0
    };

    usize i = 0;
    while (i < CMD_BUFFERS) {
        VkSemaphore semaphore = VK_NULL_HANDLE;
        if (vkCreateSemaphore(window->device, &semaphore_info, NULL, &semaphore) != VK_SUCCESS) {
            destroyVulkan(window);
            return FAIL;
        }
        window->image_ready[i] = semaphore;
        i++;
    }

    return OK;
}

int setInFlight(Window* window) {
    VkFenceCreateInfo fence_info = {
        .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
        .pNext = NULL,
        .flags = VK_FENCE_CREATE_SIGNALED_BIT
    };
    usize i = 0;
    while (i < CMD_BUFFERS) {
        VkFence fence = VK_NULL_HANDLE;
        if (vkCreateFence(window->device, &fence_info, NULL, &fence) != VK_SUCCESS) {
            destroyVulkan(window);
            return FAIL;
        }
        window->in_flight[i] = fence;
        i++;
    }

    return OK;
}

VkSwapchainKHR createSwapchainKHR(
    VkPhysicalDevice physicalDevice,
    VkDevice device,
    VkSurfaceKHR surface,
    size_t width,
    size_t height,
    u32 graphicsFamily,
    u32 presentFamily,
    VkSwapchainKHR oldSwapchain,
    VkFormat* format,
    u32* extentWidth,
    u32* extentHeight,
    u32* imageCount
) {
    VkSurfaceCapabilitiesKHR caps;
    if (vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface, &caps) != VK_SUCCESS) {
        return VK_NULL_HANDLE;
    }

    uint32_t formatCount = 0;
    if (vkGetPhysicalDeviceSurfaceFormatsKHR(
        physicalDevice, surface, &formatCount, NULL
    ) != VK_SUCCESS || formatCount == 0) {
        return VK_NULL_HANDLE;
    }
    VkSurfaceFormatKHR* formats = malloc(formatCount * sizeof(VkSurfaceFormatKHR));
    if (formats == NULL) {
        return VK_NULL_HANDLE;
    }
    if (vkGetPhysicalDeviceSurfaceFormatsKHR(
        physicalDevice, surface, &formatCount, formats
    ) != VK_SUCCESS) {
        free(formats);
        return VK_NULL_HANDLE;
    }

    VkSurfaceFormatKHR chosen = formats[0];
    for (uint32_t i = 0; i < formatCount; i++) {
        if (formats[i].format == VK_FORMAT_B8G8R8A8_SRGB
            && formats[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            chosen = formats[i];
            break;
        }
    }
    free(formats);

    uint32_t modeCount = 0;
    if (vkGetPhysicalDeviceSurfacePresentModesKHR(
        physicalDevice, surface, &modeCount, NULL
    ) != VK_SUCCESS || modeCount == 0) {
        return VK_NULL_HANDLE;
    }
    VkPresentModeKHR* modes = malloc(modeCount * sizeof(VkPresentModeKHR));
    if (modes == NULL) {
        return VK_NULL_HANDLE;
    }
    if (vkGetPhysicalDeviceSurfacePresentModesKHR(
        physicalDevice, surface, &modeCount, modes
    ) != VK_SUCCESS) {
        free(modes);
        return VK_NULL_HANDLE;
    }

    VkPresentModeKHR mode = VK_PRESENT_MODE_FIFO_KHR;
    for (uint32_t i = 0; i < modeCount; i++) {
        if (modes[i] == VK_PRESENT_MODE_MAILBOX_KHR) {
            mode = VK_PRESENT_MODE_MAILBOX_KHR;
            break;
        }
    }
    free(modes);

    VkExtent2D extent = caps.currentExtent;
    if (extent.width == UINT32_MAX) {
        extent.width = (uint32_t)width;
        extent.height = (uint32_t)height;

        if (extent.width < caps.minImageExtent.width) extent.width = caps.minImageExtent.width;
        if (extent.width > caps.maxImageExtent.width) extent.width = caps.maxImageExtent.width;
        if (extent.height < caps.minImageExtent.height) extent.height = caps.minImageExtent.height;
        if (extent.height > caps.maxImageExtent.height) extent.height = caps.maxImageExtent.height;
    }

    uint32_t images = caps.minImageCount + 1;
    if (caps.maxImageCount != 0 && images > caps.maxImageCount) {
        images = caps.maxImageCount;
    }

    VkImageUsageFlags usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    if (caps.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT) {
        usage |= VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    }

    VkCompositeAlphaFlagBitsKHR alpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    if (!(caps.supportedCompositeAlpha & alpha)) {
        VkCompositeAlphaFlagBitsKHR options[] = {
            VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR,
            VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR,
            VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR
        };
        for (int i = 0; i < 3; i++) {
            if (caps.supportedCompositeAlpha & options[i]) {
                alpha = options[i];
                break;
            }
        }
    }

    u32 families[2] = { (u32)graphicsFamily, (u32)presentFamily };
    int shared = graphicsFamily != presentFamily;

    VkSwapchainCreateInfoKHR info = {
        .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
        .pNext = NULL,
        .flags = 0,
        .surface = surface,
        .minImageCount = images,
        .imageFormat = chosen.format,
        .imageColorSpace = chosen.colorSpace,
        .imageExtent = extent,
        .imageArrayLayers = 1,
        .imageUsage = usage,
        .imageSharingMode = shared ? VK_SHARING_MODE_CONCURRENT : VK_SHARING_MODE_EXCLUSIVE,
        .queueFamilyIndexCount = shared ? 2 : 0,
        .pQueueFamilyIndices = shared ? families : NULL,
        .preTransform = caps.currentTransform,
        .compositeAlpha = alpha,
        .presentMode = mode,
        .clipped = VK_TRUE,
        .oldSwapchain = oldSwapchain
    };

    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    if (vkCreateSwapchainKHR(device, &info, NULL, &swapchain) != VK_SUCCESS) {
        return VK_NULL_HANDLE;
    }

    if (format != NULL) {
        *format = chosen.format;
    }
    if (extentWidth != NULL) {
        *extentWidth = extent.width;
    }
    if (extentHeight != NULL) {
        *extentHeight = extent.height;
    }
    if (imageCount != NULL) {
        *imageCount = images;
    }

    return swapchain;
}

static int findQueueFamilies(
    VkPhysicalDevice physical_device,
    VkSurfaceKHR surface,
    uint32_t* out_graphic,
    uint32_t* out_present
) {
    uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(physical_device, &count, NULL);
    if (count == 0) return FAIL;

    VkQueueFamilyProperties* properties = malloc(count * sizeof(VkQueueFamilyProperties));
    if (properties == NULL) return FAIL;
    vkGetPhysicalDeviceQueueFamilyProperties(physical_device, &count, properties);

    uint32_t graphic = NO_FAMILY;
    uint32_t present = NO_FAMILY;
    uint32_t i = 0;
    while (i < count) {
        VkBool32 can_present = VK_FALSE;
        if (vkGetPhysicalDeviceSurfaceSupportKHR(
            physical_device, i, surface, &can_present
        ) != VK_SUCCESS) {
            can_present = VK_FALSE;
        }
        bool can_draw = (properties[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0;
        if (can_draw && can_present) {
            graphic = i;
            present = i;
            break;
        }
        if (can_draw && graphic == NO_FAMILY) graphic = i;
        if (can_present && present == NO_FAMILY) present = i;
        i++;
    }
    free(properties);

    if (graphic == NO_FAMILY || present == NO_FAMILY) return FAIL;
    *out_graphic = graphic;
    *out_present = present;
    return OK;
}

static bool hasSwapchainExtension(VkPhysicalDevice physical_device) {
    uint32_t count = 0;
    if (vkEnumerateDeviceExtensionProperties(
        physical_device, NULL, &count, NULL
    ) != VK_SUCCESS || count == 0) return false;

    VkExtensionProperties* properties = malloc(count * sizeof(VkExtensionProperties));
    if (properties == NULL) return false;

    bool found = false;
    if (vkEnumerateDeviceExtensionProperties(
        physical_device, NULL, &count, properties
    ) == VK_SUCCESS) {
        uint32_t i = 0;
        while (i < count && !found) {
            found = strcmp(properties[i].extensionName, VK_KHR_SWAPCHAIN_EXTENSION_NAME) == 0;
            i++;
        }
    }
    free(properties);
    return found;
}

static bool isDeviceSuitable(
    VkPhysicalDevice physical_device,
    VkSurfaceKHR surface,
    uint32_t* graphic,
    uint32_t* present
) {
    VkPhysicalDeviceProperties properties;
    vkGetPhysicalDeviceProperties(physical_device, &properties);
    if (properties.apiVersion < VK_API_VERSION_1_3) return false;

    VkPhysicalDeviceVulkan13Features features13 = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES
    };
    VkPhysicalDeviceFeatures2 features = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
        .pNext = &features13
    };
    vkGetPhysicalDeviceFeatures2(physical_device, &features);
    if (!features13.dynamicRendering || !features13.synchronization2) return false;

    return hasSwapchainExtension(physical_device) &&
        findQueueFamilies(physical_device, surface, graphic, present) == OK;
}

/* INTERNAL */

/*!
    `window` must be zeroed except for `source_win`

    \retval `OK` on success
    \retval `FAIL` on any error, everything created so far is destroyed
*/
int attachVulkan(Window* window) {
    uint32_t api_version = VK_API_VERSION_1_4;
    if (vkEnumerateInstanceVersion(&api_version) != VK_SUCCESS) goto fail;
    if (api_version < VK_API_VERSION_1_3) goto fail;
    if (api_version > VK_API_VERSION_1_4)
        api_version = VK_API_VERSION_1_4;

    VkApplicationInfo info = {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pNext = NULL,
        .pApplicationName = "sruv-app",
        .applicationVersion = VK_MAKE_VERSION(0, 0, 1),
        .pEngineName = "surv-engine",
        .engineVersion = 0,
        .apiVersion = api_version
    };

    VkInstanceCreateInfo instance_info = {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pNext = NULL,
        .flags = 0,
        .enabledLayerCount = 0,
        .ppEnabledLayerNames = NULL,
        .pApplicationInfo = &info
    };

    instance_info.ppEnabledExtensionNames = SDL_Vulkan_GetInstanceExtensions(
        &instance_info.enabledExtensionCount
    );

    if (instance_info.ppEnabledExtensionNames == NULL) goto fail;

    VkInstance instance = VK_NULL_HANDLE;
    if (vkCreateInstance(&instance_info, NULL, &instance) != VK_SUCCESS) goto fail;
    window->instance = instance;

    VkSurfaceKHR surface = VK_NULL_HANDLE;
    if (!SDL_Vulkan_CreateSurface(window->source_win, instance, NULL, &surface)) goto fail;
    window->surface = surface;

    uint32_t physical_devices_count = 0;
    if (vkEnumeratePhysicalDevices(
        instance, &physical_devices_count, NULL
    ) != VK_SUCCESS || physical_devices_count == 0) goto fail;

    VkPhysicalDevice* physical_devices = malloc(
        physical_devices_count * sizeof(VkPhysicalDevice)
    );
    if (physical_devices == NULL) goto fail;
    if (vkEnumeratePhysicalDevices(
        instance, &physical_devices_count, physical_devices
    ) != VK_SUCCESS) {
        free(physical_devices);
        goto fail;
    }

    VkPhysicalDevice using_physical_device = VK_NULL_HANDLE;
    uint32_t graphic = NO_FAMILY;
    uint32_t present = NO_FAMILY;
    uint32_t i = 0;
    while (i < physical_devices_count) {
        uint32_t device_graphic, device_present;
        if (isDeviceSuitable(
            physical_devices[i], surface, &device_graphic, &device_present
        )) {
            VkPhysicalDeviceProperties properties;
            vkGetPhysicalDeviceProperties(physical_devices[i], &properties);
            bool discrete = properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU;

            if (discrete || using_physical_device == VK_NULL_HANDLE) {
                using_physical_device = physical_devices[i];
                graphic = device_graphic;
                present = device_present;
            }
            if (discrete) break;
        }
        i++;
    }
    free(physical_devices);
    if (using_physical_device == VK_NULL_HANDLE) goto fail;

    VkPhysicalDeviceVulkan13Features supported13 = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES
    };
    VkPhysicalDeviceVulkan12Features supported12 = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
        .pNext = &supported13
    };
    VkPhysicalDeviceFeatures2 supported = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
        .pNext = &supported12
    };
    vkGetPhysicalDeviceFeatures2(using_physical_device, &supported);

    VkPhysicalDeviceVulkan13Features features13 = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
        .pNext = NULL,
        .dynamicRendering = VK_TRUE,
        .synchronization2 = VK_TRUE,
        .maintenance4 = supported13.maintenance4
    };
    VkPhysicalDeviceVulkan12Features features12 = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
        .pNext = &features13,
        .timelineSemaphore = supported12.timelineSemaphore,
        .bufferDeviceAddress = supported12.bufferDeviceAddress,
        .descriptorIndexing = supported12.descriptorIndexing,
        .runtimeDescriptorArray = supported12.runtimeDescriptorArray,
        .descriptorBindingPartiallyBound = supported12.descriptorBindingPartiallyBound
    };

    float priority = 1.0f;
    VkDeviceQueueCreateInfo queues[2];
    uint32_t queue_count = 0;

    queues[queue_count++] = (VkDeviceQueueCreateInfo){
        .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .pNext = NULL,
        .flags = 0,
        .queueFamilyIndex = graphic,
        .queueCount = 1,
        .pQueuePriorities = &priority
    };
    if (present != graphic) {
        queues[queue_count++] = (VkDeviceQueueCreateInfo){
            .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
            .pNext = NULL,
            .flags = 0,
            .queueFamilyIndex = present,
            .queueCount = 1,
            .pQueuePriorities = &priority
        };
    }

    const char* extensions[] = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };
    VkPhysicalDeviceFeatures2 features = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
        .pNext = &features12,
        .features = { .samplerAnisotropy = supported.features.samplerAnisotropy }
    };

    VkDeviceCreateInfo device_info = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .pNext = &features,
        .flags = 0,
        .queueCreateInfoCount = queue_count,
        .pQueueCreateInfos = queues,
        .enabledLayerCount = 0,
        .ppEnabledLayerNames = NULL,
        .enabledExtensionCount = 1,
        .ppEnabledExtensionNames = extensions,
        .pEnabledFeatures = NULL
    };

    VkDevice device = VK_NULL_HANDLE;
    if (vkCreateDevice(
        using_physical_device, &device_info, NULL, &device
    ) != VK_SUCCESS) goto fail;
    window->device = device;

    VkQueue graphic_queue = VK_NULL_HANDLE;
    vkGetDeviceQueue(device, graphic, 0, &graphic_queue);
    VkQueue present_queue = VK_NULL_HANDLE;
    vkGetDeviceQueue(device, present, 0, &present_queue);

    int window_width, window_height;
    if (!SDL_GetWindowSizeInPixels(
        window->source_win, &window_width, &window_height
    )) goto fail;

    window->swapchain = createSwapchainKHR(
        using_physical_device,
        device,
        surface,
        window_width,
        window_height,
        graphic,
        present,
        VK_NULL_HANDLE,

        &window->format,
        &window->extent_width,
        &window->extent_height,
        NULL
    );
    if (window->swapchain == VK_NULL_HANDLE) goto fail;

    VkCommandPoolCreateInfo cmd_pool_info = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .pNext = NULL,
        .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
        .queueFamilyIndex = graphic
    };

    VkCommandPool pool = VK_NULL_HANDLE;
    if (vkCreateCommandPool(
        device, &cmd_pool_info, NULL, &pool
    ) != VK_SUCCESS) goto fail;
    window->cmd_pool = pool;

    VkCommandBufferAllocateInfo cmd_buffers_alloca_info = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .pNext = NULL,
        .commandPool = pool,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = (uint32_t)CMD_BUFFERS
    };

    window->cmd_buffers = calloc(CMD_BUFFERS, sizeof(VkCommandBuffer));
    if (window->cmd_buffers == NULL) goto fail;
    if (vkAllocateCommandBuffers(
        device, &cmd_buffers_alloca_info, window->cmd_buffers
    ) != VK_SUCCESS) goto fail;

    window->physical_device = using_physical_device;
    window->graphic_family  = graphic;
    window->present_family  = present;
    window->graphic_queue   = graphic_queue;
    window->present_queue   = present_queue;
    window->frame           = 0;

    if (allocaImages(window)  != OK) return FAIL;
    if (setImageViews(window) != OK) return FAIL;
    if (setImageReady(window) != OK) return FAIL;
    if (setRenderDone(window) != OK) return FAIL;
    if (setInFlight(window)   != OK) return FAIL;

    if (initRender(window) != OK) goto fail;

    return initVMA(window);

fail:
    detachVulkan(window);
    return FAIL;
}

void clearVk(Window* window) {
    usize i = 0;
    while (i < CMD_BUFFERS) {
        if (window->in_flight) vkDestroyFence(window->device, window->in_flight[i], NULL);
        if (window->image_ready) vkDestroySemaphore(window->device, window->image_ready[i], NULL);
        i++;
    }
    i = 0;
    while (i < window->image_count) {
        if (window->render_done) vkDestroySemaphore(window->device, window->render_done[i], NULL);
        if (window->image_views) vkDestroyImageView(window->device, window->image_views[i], NULL);
        i++;
    }

    free(window->in_flight);
    free(window->image_ready);
    free(window->render_done);
    free(window->image_views);
    free(window->swapchain_images);
    window->in_flight        = NULL;
    window->image_ready      = NULL;
    window->render_done      = NULL;
    window->image_views      = NULL;
    window->swapchain_images = NULL;
    window->image_count      = 0;
    window->vertex_shader    = NULL;
}

void destroyVulkan(Window* window) {
    VkDevice device = window->device;

    if (device != VK_NULL_HANDLE) {
        vkDeviceWaitIdle(device);

        clearVk(window);

        vkDestroyCommandPool(device, window->cmd_pool, NULL);
        vkDestroySwapchainKHR(device, window->swapchain, NULL);
        vkDestroyDevice(device, NULL);
    }

    free(window->cmd_buffers);
    free(window->vertices);

    if (window->instance != VK_NULL_HANDLE) {
        if (window->surface != VK_NULL_HANDLE)
            SDL_Vulkan_DestroySurface(window->instance, window->surface, NULL);
        vkDestroyInstance(window->instance, NULL);
    }

    SDL_Window* source_win = window->source_win;
    memset(window, 0, sizeof *window);
    window->source_win = source_win;
}

void cmdPipelineBarrier2(
    VkCommandBuffer commandBuffer,
    VkImage image,
    VkImageLayout oldLayout,
    VkImageLayout newLayout
) {
    VkImageLayout from = oldLayout;
    VkImageLayout to = newLayout;

    VkPipelineStageFlags2 srcStage = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    VkAccessFlags2 srcAccess = VK_ACCESS_2_MEMORY_WRITE_BIT;
    VkPipelineStageFlags2 dstStage = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    VkAccessFlags2 dstAccess = VK_ACCESS_2_MEMORY_WRITE_BIT | VK_ACCESS_2_MEMORY_READ_BIT;

    if (from == VK_IMAGE_LAYOUT_UNDEFINED) {
        srcStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        srcAccess = 0;
    }
    if (to == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL) {
        dstStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        dstAccess = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
    }
    if (from == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL) {
        srcStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        srcAccess = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
    }
    if (to == VK_IMAGE_LAYOUT_PRESENT_SRC_KHR) {
        dstStage = VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT;
        dstAccess = 0;
    }

    VkImageMemoryBarrier2 barrier = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
        .pNext = NULL,
        .srcStageMask = srcStage,
        .srcAccessMask = srcAccess,
        .dstStageMask = dstStage,
        .dstAccessMask = dstAccess,
        .oldLayout = from,
        .newLayout = to,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = image,
        .subresourceRange = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .baseMipLevel = 0,
            .levelCount = 1,
            .baseArrayLayer = 0,
            .layerCount = 1
        }
    };

    VkDependencyInfo dependency = {
        .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
        .pNext = NULL,
        .dependencyFlags = 0,
        .imageMemoryBarrierCount = 1,
        .pImageMemoryBarriers = &barrier
    };

    vkCmdPipelineBarrier2(commandBuffer, &dependency);
}

VkResult queueSubmit2(
    VkQueue queue,
    VkCommandBuffer commandBuffer,
    VkSemaphore waitSemaphore,
    VkSemaphore signalSemaphore,
    VkFence fence
) {
    VkSemaphoreSubmitInfo wait = {
        .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
        .pNext = NULL,
        .semaphore = waitSemaphore,
        .value = 0,
        .stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
        .deviceIndex = 0
    };
    VkSemaphoreSubmitInfo signal = {
        .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
        .pNext = NULL,
        .semaphore = signalSemaphore,
        .value = 0,
        .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
        .deviceIndex = 0
    };
    VkCommandBufferSubmitInfo command = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
        .pNext = NULL,
        .commandBuffer = commandBuffer,
        .deviceMask = 0
    };

    VkSubmitInfo2 info = {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
        .pNext = NULL,
        .flags = 0,
        .waitSemaphoreInfoCount = waitSemaphore != VK_NULL_HANDLE,
        .pWaitSemaphoreInfos = &wait,
        .commandBufferInfoCount = 1,
        .pCommandBufferInfos = &command,
        .signalSemaphoreInfoCount = signalSemaphore != VK_NULL_HANDLE,
        .pSignalSemaphoreInfos = &signal
    };

    return vkQueueSubmit2(queue, 1, &info, fence);
}

VkResult queuePresentKHR(
    VkQueue queue,
    VkSwapchainKHR swapchain,
    size_t imageIndex,
    VkSemaphore waitSemaphore
) {
    uint32_t index = (uint32_t)imageIndex;

    VkPresentInfoKHR info = {
        .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
        .pNext = NULL,
        .waitSemaphoreCount = waitSemaphore != VK_NULL_HANDLE,
        .pWaitSemaphores = &waitSemaphore,
        .swapchainCount = 1,
        .pSwapchains = &swapchain,
        .pImageIndices = &index,
        .pResults = NULL
    };

    return vkQueuePresentKHR(queue, &info);
}

/*!
    \retval `OK` on success, or when the window is minimized and there is nothing to do
    \retval `FAIL` on any error, the whole Vulkan state is destroyed
*/
int recreate(Window* window) {
    int width, height;
    if (!SDL_GetWindowSizeInPixels(window->source_win, &width, &height)) {
        destroyVulkan(window);
        return FAIL;
    }
    if (
        width == 0 || height == 0 ||
        (SDL_GetWindowFlags(window->source_win) & SDL_WINDOW_MINIMIZED)
    ) return OK;

    vkDeviceWaitIdle(window->device);

    VkSwapchainKHR old = window->swapchain;
    VkSwapchainKHR swapchain = createSwapchainKHR(
        window->physical_device,
        window->device,
        window->surface,
        width,
        height,
        window->graphic_family,
        window->present_family,
        old,

        &window->format,
        &window->extent_width,
        &window->extent_height,
        NULL
    );
    if (swapchain == VK_NULL_HANDLE) {
        destroyVulkan(window);
        return FAIL;
    }

    clearVk(window);
    vkDestroySwapchainKHR(window->device, old, NULL);
    window->swapchain = swapchain;

    if (allocaImages(window)  != OK) return FAIL;
    if (setImageViews(window) != OK) return FAIL;
    if (setImageReady(window) != OK) return FAIL;
    if (setRenderDone(window) != OK) return FAIL;
    return setInFlight(window);
}

int draw(Window* window) {
    if (window->device == VK_NULL_HANDLE) return FAIL;

    if (vkWaitForFences(
        window->device,
        1,
        &window->in_flight[window->frame],
        VK_TRUE,
        UINT64_MAX
    ) != VK_SUCCESS) return FAIL;

    u32 index = 0;
    VkResult acquired = vkAcquireNextImageKHR(
        window->device,
        window->swapchain,
        UINT64_MAX,
        window->image_ready[window->frame],
        VK_NULL_HANDLE,
        &index
    );

    if (acquired == VK_ERROR_OUT_OF_DATE_KHR)
        return recreate(window);
    if (acquired != VK_SUCCESS && acquired != VK_SUBOPTIMAL_KHR)
        return FAIL;

    if (vkResetCommandBuffer(window->cmd_buffers[window->frame], 0) != VK_SUCCESS)
        goto broken;

    VkCommandBufferBeginInfo cmd_buf_begin_info = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .pNext = NULL,
        .flags = 0,
        .pInheritanceInfo = NULL
    };
    if (vkBeginCommandBuffer(window->cmd_buffers[window->frame], &cmd_buf_begin_info) != VK_SUCCESS)
        goto broken;

    cmdPipelineBarrier2(
        window->cmd_buffers[window->frame],
        window->swapchain_images[index],
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
    );

    VkRenderingAttachmentInfo color = {
        .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .pNext = NULL,
        .imageView = window->image_views[index],
        .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        .resolveMode = VK_RESOLVE_MODE_NONE,
        .resolveImageView = VK_NULL_HANDLE,
        .resolveImageLayout = VK_IMAGE_LAYOUT_UNDEFINED,
        .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
        .clearValue = {
            .color = {
                .float32 = {
                    (float)0, (float)0, (float)0, (float)1
                } 
            } 
        }
    };
    VkRenderingInfo rendering_info = {
        .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
        .pNext = NULL,
        .flags = 0,
        .renderArea = {
            .offset = {0, 0},
            .extent = {window->extent_width, window->extent_height}
        },
        .layerCount = 1,
        .viewMask = 0,
        .colorAttachmentCount = 1,
        .pColorAttachments = &color,
        .pDepthAttachment = NULL,
        .pStencilAttachment = NULL
    };
    vkCmdBeginRendering(window->cmd_buffers[window->frame], &rendering_info);
    vkCmdEndRendering(window->cmd_buffers[window->frame]);

    cmdPipelineBarrier2(
        window->cmd_buffers[window->frame],
        window->swapchain_images[index],
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_PRESENT_SRC_KHR
    );
    if (vkEndCommandBuffer(window->cmd_buffers[window->frame]) != VK_SUCCESS)
        goto broken;

    if (vkResetFences(window->device, 1, &window->in_flight[window->frame]) != VK_SUCCESS)
        goto broken;
    if (queueSubmit2(
        window->graphic_queue,
        window->cmd_buffers[window->frame],
        window->image_ready[window->frame],
        window->render_done[index],
        window->in_flight[window->frame]
    ) != VK_SUCCESS) goto broken;

    VkResult presented = queuePresentKHR(
        window->present_queue,
        window->swapchain,
        index,
        window->render_done[index]
    );
    window->frame = (window->frame + 1) % CMD_BUFFERS;

    if (
        presented == VK_ERROR_OUT_OF_DATE_KHR ||
        presented == VK_SUBOPTIMAL_KHR ||
        acquired == VK_SUBOPTIMAL_KHR
    ) return recreate(window);

    return presented == VK_SUCCESS ? OK : FAIL;

broken:
    recreate(window);
    return FAIL;
}

int setShaders(Window* window) {
    
}

int start(Window* window) {
    setShaders(window);
}