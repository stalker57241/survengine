/* STD */
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <stddef.h>
#include <stdio.h>
/* EXTERNAL */

#include <vulkan/vulkan.h>
#include <SDL3/SDL_vulkan.h>
#include <vulkan/vulkan_core.h>


/* PUBLIC  */
#include "surv/common.h"
#include "surv/render/render.h"
#include "surv/core.h"
#include "surv/render/vma.h"
#include "surv/render/window.h"
/* INTERNAL */
#include "render.h"
#include "window.h"
#include "material.h"
#include "buffer.h"

#define DESCRIPTOR_POOL_MAX_SETS 128

static RenderEngine renderEngine;

#define NO_FAMILY UINT32_MAX
const char* LAYERS[] = { "VK_LAYER_KHRONOS_validation" };
const u32 LAYER_COUNT = sizeof(LAYERS) / sizeof(const char*);

int initVMA() {
    VmaAllocatorCreateInfo allocator_info = {
        .physicalDevice = renderEngine.physical_device,
        .device = renderEngine.device,
        .instance = renderEngine.instance,
        .vulkanApiVersion = VK_API_VERSION_1_3
    };
    if (vmaCreateAllocator(&allocator_info, &renderEngine.allocator) != VK_SUCCESS) {
        return FAIL;
    }

    return OK;
}
void destroyVMA() {
    vmaDestroyAllocator(renderEngine.allocator);
    renderEngine.allocator = VK_NULL_HANDLE;
}
int allocaImages(Window* window) {
    u32 images_count = 0;
    if (vkGetSwapchainImagesKHR(
        renderEngine.device, window->swapchain, &images_count, NULL
    ) != VK_SUCCESS || images_count == 0) return FAIL;

    window->image_count      = images_count;
    window->swapchain_images = calloc(images_count, sizeof(VkImage));
    window->image_views      = calloc(images_count, sizeof(VkImageView));
    window->render_done      = calloc(images_count, sizeof(VkSemaphore));
    if (
        window->swapchain_images == NULL ||
        window->image_views == NULL ||
        window->render_done == NULL
    ) return FAIL;

    if (vkGetSwapchainImagesKHR(
        renderEngine.device,
        window->swapchain,
        &images_count,
        window->swapchain_images
    ) != VK_SUCCESS) return FAIL;

    return OK;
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
        if (vkCreateImageView(renderEngine.device, &image_view_info, NULL, &view) != VK_SUCCESS) {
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
        if (vkCreateSemaphore(renderEngine.device, &semaphore_info, NULL, &semaphore) != VK_SUCCESS) {
            detachVulkan(window);
            return FAIL;
        }
        window->render_done[i] = semaphore;
        i++;
    }

    return OK;
}

int setImageReady(Window* window) {
    window->image_ready = calloc(CMD_BUFFERS, sizeof(VkSemaphore));
    if (!window->image_ready) return FAIL;
    VkSemaphoreCreateInfo semaphore_info = {
        .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
        .pNext = NULL,
        .flags = 0
    };

    usize i = 0;
    while (i < CMD_BUFFERS) {
        VkSemaphore semaphore = VK_NULL_HANDLE;
        if (vkCreateSemaphore(renderEngine.device, &semaphore_info, NULL, &semaphore) != VK_SUCCESS) {
            return FAIL;
        }
        window->image_ready[i] = semaphore;
        i++;
    }

    return OK;
}

int setInFlight(Window* window) {
    window->in_flight = calloc(CMD_BUFFERS, sizeof(VkFence));
    if (!window->in_flight) return FAIL;
    VkFenceCreateInfo fence_info = {
        .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
        .pNext = NULL,
        .flags = VK_FENCE_CREATE_SIGNALED_BIT
    };
    usize i = 0;
    while (i < CMD_BUFFERS) {
        VkFence fence = VK_NULL_HANDLE;
        if (vkCreateFence(renderEngine.device, &fence_info, NULL, &fence) != VK_SUCCESS) {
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
    uint32_t* out_graphic,
    uint32_t* out_present
) {
    uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(physical_device, &count, NULL);
    if (count == 0) {fprintf(stderr, "No devices\n"); return FAIL;}

    VkQueueFamilyProperties* properties = malloc(count * sizeof(VkQueueFamilyProperties));
    if (properties == NULL) {fprintf(stderr, "No properties\n"); return FAIL;}
    vkGetPhysicalDeviceQueueFamilyProperties(physical_device, &count, properties);

    uint32_t graphic = NO_FAMILY;
    uint32_t present = NO_FAMILY;
    uint32_t i = 0;
    while (i < count) {
        bool can_present = SDL_Vulkan_GetPresentationSupport(getRenderEngine()->instance, physical_device, i);
        if (!can_present) fprintf(stderr, "SDL error: %s\n",SDL_GetError());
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

    if (graphic == NO_FAMILY || present == NO_FAMILY) {fprintf(stderr, "Not found\n"); return FAIL;}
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
        findQueueFamilies(physical_device, graphic, present) == OK;
}

/* INTERNAL */

static const VkApplicationInfo makeAppInfo(u32 api_version) {
    return (VkApplicationInfo) {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pNext = NULL,
        .pApplicationName = survGetApplicationName(),
        .applicationVersion = survGetApplicationVersion(),
        .pEngineName = "survengine",
        .engineVersion = VK_MAKE_VERSION(0, 1, 0),
        .apiVersion = api_version
    };
}
static const VkInstanceCreateInfo makeInstanceInfo(const VkApplicationInfo* info, const char** layers, u32 count) {
    return (VkInstanceCreateInfo) {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pNext = NULL,
        .flags = 0,
        .enabledLayerCount = count,
        .ppEnabledLayerNames = layers,
        .pApplicationInfo = info
    };
}
int initVulkan ( void ) {
    u32 api_version = VK_API_VERSION_1_4;
    u32 rc = OK;
    if (vkEnumerateInstanceVersion(&api_version) != VK_SUCCESS) { fprintf(stderr, "Vulkan failed to enum version\n"); rc = FAIL; goto fail; }
    if (api_version < VK_API_VERSION_1_3) { fprintf(stderr, "Vulkan API not supported\n"); rc = FAIL; goto fail; }
    api_version = MIN(api_version, VK_API_VERSION_1_4);

    if (SDL_Vulkan_LoadLibrary(NULL) == false) {
        return FAIL;
    }

    const VkApplicationInfo appinfo = makeAppInfo(api_version);
    VkInstanceCreateInfo instance_info = makeInstanceInfo(&appinfo, LAYERS, 0);

    instance_info.ppEnabledExtensionNames = SDL_Vulkan_GetInstanceExtensions(&instance_info.enabledExtensionCount);
    if (instance_info.ppEnabledExtensionNames == NULL) {fprintf(stderr, "No enabled extensions\n"); rc = FAIL; goto fail; }

    VkInstance instance = VK_NULL_HANDLE;
    if (vkCreateInstance(&instance_info, NULL, &instance) != VK_SUCCESS) { fprintf(stderr, "Failed to create instance\n"); rc = FAIL; goto fail; }
    renderEngine.instance = instance;

    uint32_t physical_devices_count = 0;
    if (vkEnumeratePhysicalDevices(
        renderEngine.instance, &physical_devices_count, NULL
    ) != VK_SUCCESS || physical_devices_count == 0) { fprintf(stderr, "No devices\n"); rc = FAIL; goto fail; }

    VkPhysicalDevice* physical_devices = malloc(
        physical_devices_count * sizeof(VkPhysicalDevice)
    );
    if (physical_devices == NULL) { rc = FAIL; goto fail; }
    if (vkEnumeratePhysicalDevices(
        renderEngine.instance, &physical_devices_count, physical_devices
    ) != VK_SUCCESS) {
        free(physical_devices);
        fprintf(stderr, "Failed to enumerate devices \n");
        rc = FAIL;
        goto fail;
    }

    VkPhysicalDevice using_physical_device = VK_NULL_HANDLE;
    uint32_t graphic = NO_FAMILY;
    uint32_t present = NO_FAMILY;
    uint32_t i = 0;
    while (i < physical_devices_count) {
        uint32_t device_graphic, device_present;
        if (isDeviceSuitable(
            physical_devices[i], &device_graphic, &device_present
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
    if (using_physical_device == VK_NULL_HANDLE) { fprintf(stderr, "Failed to find compatible device\n"); rc = FAIL; goto fail; }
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
    ) != VK_SUCCESS) { rc = FAIL; goto fail; }
    renderEngine.device = device;

    VkQueue graphic_queue = VK_NULL_HANDLE;
    vkGetDeviceQueue(device, graphic, 0, &graphic_queue);
    VkQueue present_queue = VK_NULL_HANDLE;
    vkGetDeviceQueue(device, present, 0, &present_queue);

    renderEngine.physical_device = using_physical_device;
    renderEngine.graphic_family  = graphic;
    renderEngine.present_family  = present;
    renderEngine.graphic_queue   = graphic_queue;
    renderEngine.present_queue   = present_queue;

    VkCommandPoolCreateInfo cmd_pool_info = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .pNext = NULL,
        .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
        .queueFamilyIndex = getRenderEngine()->graphic_family
    };

    VkCommandPool cmd_pool = VK_NULL_HANDLE;
    if (vkCreateCommandPool(
        device, &cmd_pool_info, NULL, &cmd_pool
    ) != VK_SUCCESS) { rc = FAIL; goto fail; }
    renderEngine.cmd_pool = cmd_pool;

    if (initVMA() != OK) { fprintf(stderr, "Failed to init VMA\n"); rc = FAIL; goto fail; }

    VkDescriptorPoolSize poolSizes[] = {
        { .type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, .descriptorCount = DESCRIPTOR_POOL_MAX_SETS },
        { .type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, .descriptorCount = DESCRIPTOR_POOL_MAX_SETS }
    };

    VkDescriptorPoolCreateInfo descriptor_pool_info = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .pNext = NULL,
        .poolSizeCount = sizeof(poolSizes) / sizeof(VkDescriptorPoolSize),
        .pPoolSizes = poolSizes,
        .maxSets = DESCRIPTOR_POOL_MAX_SETS,
        .flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT,
    };

    VkDescriptorPool descriptor_pool = VK_NULL_HANDLE;
    if (vkCreateDescriptorPool(
        device, &descriptor_pool_info, NULL, &descriptor_pool
    ) != VK_SUCCESS) { fprintf(stderr, "Failed to create descriptor pool\n"); rc = FAIL; goto fail; }

    renderEngine.descriptor_pool = descriptor_pool;

fail:
    if (rc == FAIL) {
        destroyVulkan();
    }
    return rc;
}

int attachVulkan(Window* window) {
    uint32_t api_version = VK_API_VERSION_1_4;
    if (vkEnumerateInstanceVersion(&api_version) != VK_SUCCESS) {
        printf("Failed to enum vulkan version\n");
        goto fail;
    }
    if (api_version < VK_API_VERSION_1_3) {
        printf("VK_API version too low\n");
        goto fail;
    }
    api_version = MIN(api_version, VK_API_VERSION_1_4);

    VkSurfaceKHR surface = VK_NULL_HANDLE;
    if (!SDL_Vulkan_CreateSurface(window->source_win, renderEngine.instance, NULL, &surface)) {
        printf("Failed to create surface. Error: %s\n", SDL_GetError());
        goto fail;
    }
    window->surface = surface;

    int window_width, window_height;
    if (!SDL_GetWindowSizeInPixels(
        window->source_win, &window_width, &window_height
    )) {
        printf("Failed to get window size\n");
        goto fail;
    }
    window->swapchain = createSwapchainKHR(
        getRenderEngine()->physical_device,
        getRenderEngine()->device,
        surface,
        window_width,
        window_height,
        getRenderEngine()->graphic_family,
        getRenderEngine()->present_family,
        VK_NULL_HANDLE,
        &window->format,
        &window->extent_width,
        &window->extent_height,
        NULL
    );
    if (window->swapchain == VK_NULL_HANDLE) {
        printf("Failed to create swapchain\n");
        goto fail;
    }


    VkCommandBufferAllocateInfo cmd_buffers_alloca_info = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .pNext = NULL,
        .commandPool = getRenderEngine()->cmd_pool,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = (uint32_t)CMD_BUFFERS
    };

    window->cmd_buffers = calloc(CMD_BUFFERS, sizeof(VkCommandBuffer));
    if (window->cmd_buffers == NULL) goto fail;
    if (vkAllocateCommandBuffers(
        getRenderEngine()->device, &cmd_buffers_alloca_info, window->cmd_buffers
    ) != VK_SUCCESS) goto fail;

    window->frame = 0;

    if (allocaImages(window)    != OK) goto fail;
    if (setImageViews(window)   != OK) goto fail;
    if (setImageReady(window)   != OK) goto fail;
    if (setRenderDone(window)   != OK) goto fail;
    if (setInFlight(window)     != OK) goto fail;

    return OK;

fail:
    detachVulkan(window);
    return FAIL;
}

void clearSwapchain(Window* window) {
    usize i = 0;
    while (i < window->image_count) {
        if (window->render_done) vkDestroySemaphore(renderEngine.device, window->render_done[i], NULL);
        if (window->image_views) vkDestroyImageView(renderEngine.device, window->image_views[i], NULL);
        i++;
    }

    free(window->render_done);
    free(window->image_views);
    free(window->swapchain_images);
    window->render_done      = NULL;
    window->image_views      = NULL;
    window->swapchain_images = NULL;
    window->image_count      = 0;
}
void clearSync(Window* window) {
    if (renderEngine.device != VK_NULL_HANDLE) {
        for (usize i = 0; i < CMD_BUFFERS; i ++) {
            if (window->in_flight)      vkDestroyFence(renderEngine.device, window->in_flight[i], NULL);
            if (window->image_ready)    vkDestroySemaphore(renderEngine.device, window->image_ready[i], NULL);
        }
    }
    free(window->in_flight);
    free(window->image_ready);

    window->in_flight        = NULL;
    window->image_ready      = NULL;
}

void detachVulkan(Window* window) {
    VkDevice device = renderEngine.device;

    if (device != VK_NULL_HANDLE) {
        vkDeviceWaitIdle(device);

        clearSync(window);
        clearSwapchain(window);
        if (window->swapchain != VK_NULL_HANDLE) {
            vkDestroySwapchainKHR(device, window->swapchain, NULL);
            window->swapchain = VK_NULL_HANDLE;
        }
        
        if (window->cmd_buffers && renderEngine.cmd_pool != VK_NULL_HANDLE) {
            vkFreeCommandBuffers(device, renderEngine.cmd_pool, CMD_BUFFERS, window->cmd_buffers);
        }
    }

    free(window->cmd_buffers);
    window->cmd_buffers = NULL;

    if (renderEngine.instance != VK_NULL_HANDLE && window->surface != VK_NULL_HANDLE) {
        SDL_Vulkan_DestroySurface(renderEngine.instance, window->surface, NULL);
        window->surface = VK_NULL_HANDLE;
    }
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

int recreate(Window* window) {
    int width, height;
    if (!SDL_GetWindowSizeInPixels(window->source_win, &width, &height)) {
        detachVulkan(window);
        return FAIL;
    }
    if (
        width == 0 || height == 0 ||
        (SDL_GetWindowFlags(window->source_win) & SDL_WINDOW_MINIMIZED)
    ) return OK;

    vkDeviceWaitIdle(renderEngine.device);

    VkSwapchainKHR old = window->swapchain;
    VkSwapchainKHR swapchain = createSwapchainKHR(
        renderEngine.physical_device,
        renderEngine.device,
        window->surface,
        width,
        height,
        renderEngine.graphic_family,
        renderEngine.present_family,
        old,

        &window->format,
        &window->extent_width,
        &window->extent_height,
        NULL
    );
    if (swapchain == VK_NULL_HANDLE) {
        detachVulkan(window);
        return FAIL;
    }

    clearSwapchain(window);
    vkDestroySwapchainKHR(renderEngine.device, old, NULL);
    window->swapchain = swapchain;

    if (allocaImages(window)  != OK) return FAIL;
    if (setImageViews(window) != OK) return FAIL;
    return setRenderDone(window);
}

static void drawVertices(Window* window, SurvVertexBuffer* vb, u32 vertex_count) {
    if (window->current_material == VK_NULL_HANDLE || vertex_count == 0) return;

    VkCommandBuffer cmd = window->cmd_buffers[window->frame];
    VkViewport viewport = {
        .x = 0.0f,
        .y = (float)window->extent_height,
        .width = (float)window->extent_width,
        .height = -(float)window->extent_height,
        .minDepth = 0.0f,
        .maxDepth = 1.0f
    };
    VkRect2D scissor = {
        .offset = {0, 0},
        .extent = {window->extent_width, window->extent_height}
    };
    VkDeviceSize offset = 0;

    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, window->current_material->pipeline);
    if (window->current_material->set != VK_NULL_HANDLE) vkCmdBindDescriptorSets(
        cmd,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        window->current_material->pipeline_layout,
        0,
        1, &window->current_material->set,
        0, NULL
    );
    vkCmdSetViewport(cmd, 0, 1, &viewport);
    vkCmdSetScissor(cmd, 0, 1, &scissor);
    vkCmdBindVertexBuffers(cmd, 0, 1, &vb->buffer, &offset);
    vkCmdDraw(cmd, vertex_count, 1, 0, 0);
}

int survRDrawVertices(Window* window, SurvVertexBuffer* vb, u32 vertex_count) {
    if (renderEngine.device == VK_NULL_HANDLE) return FAIL;

    if (vkWaitForFences(
        renderEngine.device,
        1,
        &window->in_flight[window->frame],
        VK_TRUE,
        UINT64_MAX
    ) != VK_SUCCESS) return FAIL;

    u32 index = 0;
    VkResult acquired = vkAcquireNextImageKHR(
        renderEngine.device,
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
    drawVertices(window, vb, vertex_count);
    vkCmdEndRendering(window->cmd_buffers[window->frame]);

    cmdPipelineBarrier2(
        window->cmd_buffers[window->frame],
        window->swapchain_images[index],
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_IMAGE_LAYOUT_PRESENT_SRC_KHR
    );
    if (vkEndCommandBuffer(window->cmd_buffers[window->frame]) != VK_SUCCESS)
        goto broken;

    if (vkResetFences(renderEngine.device, 1, &window->in_flight[window->frame]) != VK_SUCCESS)
        goto broken;
    if (queueSubmit2(
        renderEngine.graphic_queue,
        window->cmd_buffers[window->frame],
        window->image_ready[window->frame],
        window->render_done[index],
        window->in_flight[window->frame]
    ) != VK_SUCCESS) goto broken;

    VkResult presented = queuePresentKHR(
        renderEngine.present_queue,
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
RenderEngine* getRenderEngine ( void ) {
    return &renderEngine;
}

void destroyVulkan ( void ) {
    if (renderEngine.device != VK_NULL_HANDLE) {

        vkDeviceWaitIdle(renderEngine.device);
        
        if (renderEngine.allocator != NULL) destroyVMA();

        if (renderEngine.descriptor_pool != VK_NULL_HANDLE) {
            vkDestroyDescriptorPool(renderEngine.device, renderEngine.descriptor_pool, NULL);
            renderEngine.descriptor_pool = VK_NULL_HANDLE;
        }
        if (renderEngine.cmd_pool != VK_NULL_HANDLE) {
            vkDestroyCommandPool(renderEngine.device, renderEngine.cmd_pool, NULL);
            renderEngine.cmd_pool = VK_NULL_HANDLE;
        }
        vkDestroyDevice(renderEngine.device, NULL);
        renderEngine.device = VK_NULL_HANDLE;
        renderEngine.physical_device = VK_NULL_HANDLE;
    }
    if (renderEngine.instance != VK_NULL_HANDLE) {
        vkDestroyInstance(renderEngine.instance, NULL);
        renderEngine.instance = VK_NULL_HANDLE;
    }
    SDL_Vulkan_UnloadLibrary ( );
}