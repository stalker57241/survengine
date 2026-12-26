#include <stdarg.h>
#include <stdlib.h>
#include <vulkan/vulkan_core.h>

#include "surv/file.h"
#include "surv/render/render.h"
#include "surv/render/window.h"
#include "surv/common.h"

#include "window.h"
#include "buffer.h"
#include "render.h"
#include "material.h"
#include "texture.h"


static VkVertexInputBindingDescription* vert_bindings = NULL;
static usize vert_binding_count = 0;
static VkVertexInputAttributeDescription* vert_attributes = NULL;
static usize vert_attribute_count = 0;

static const VkPipelineInputAssemblyStateCreateInfo input_asm_state = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
    .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
    .primitiveRestartEnable = VK_FALSE
};
static const VkPipelineViewportStateCreateInfo viewport_state = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
    .viewportCount = 1,
    .scissorCount = 1
};
static const VkDynamicState dynamic_states[] = {
    VK_DYNAMIC_STATE_VIEWPORT,
    VK_DYNAMIC_STATE_SCISSOR
};
static const VkPipelineDynamicStateCreateInfo dynamic_state = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
    .dynamicStateCount = sizeof(dynamic_states) / sizeof(VkDynamicState),
    .pDynamicStates = dynamic_states
};
    
static const VkPipelineRasterizationStateCreateInfo rasterization_state = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
    .polygonMode = VK_POLYGON_MODE_FILL,
    .cullMode = VK_CULL_MODE_BACK_BIT,
    .frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE,
    .lineWidth = 1.0f
};
static const VkPipelineMultisampleStateCreateInfo multisample_state = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
    .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT
};

static const VkPipelineColorBlendAttachmentState blend_attachment = {
    .blendEnable = VK_FALSE,
    .colorWriteMask =
        VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
        VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT
};
static const VkPipelineColorBlendStateCreateInfo blend_state = {
    .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
    .attachmentCount = 1,
    .pAttachments = &blend_attachment
};
   
static VkPipelineRenderingCreateInfo makePipelineRenderingInfo(const VkFormat* formats, u32 count) {
    return (VkPipelineRenderingCreateInfo) {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
        .colorAttachmentCount = count,
        .pColorAttachmentFormats = formats
    };
}

static const VkGraphicsPipelineCreateInfo makeGraphicsPipelineInfo(
    const void* next,
    const VkPipelineShaderStageCreateInfo* stages, usize count,
    const VkPipelineVertexInputStateCreateInfo* vertex_input_state,
    VkPipelineLayout layout
) {
    return (VkGraphicsPipelineCreateInfo) {
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .pNext = next,
        .stageCount = count,
        .pStages = stages,
        .pVertexInputState = vertex_input_state,
        .pInputAssemblyState = &input_asm_state,
        .pViewportState = &viewport_state,
        .pRasterizationState = &rasterization_state,
        .pMultisampleState = &multisample_state,
        .pColorBlendState = &blend_state,
        .pDynamicState = &dynamic_state,
        .layout = layout,
        .renderPass = VK_NULL_HANDLE,
        .basePipelineIndex = -1
    };
}
static const VkPipelineVertexInputStateCreateInfo createPipelineVertexInputStateInfo(
    VkVertexInputBindingDescription* bindings,
    usize binding_count,
    VkVertexInputAttributeDescription* attributes,
    usize attribute_count
) {
    return (VkPipelineVertexInputStateCreateInfo) {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        .vertexBindingDescriptionCount = binding_count,
        .pVertexBindingDescriptions = bindings,
        .vertexAttributeDescriptionCount = attribute_count,
        .pVertexAttributeDescriptions = attributes
    };
}

static const VkShaderStageFlagBits convertStage(enum SurvShaderStageBits stage) {
    return (VkShaderStageFlagBits) stage;
}
static const VkDescriptorType convertType(enum SurvDescriptorType type) {
    switch (type)
    {
    case SURV_DESCRIPTOR_SAMPLER: return VK_DESCRIPTOR_TYPE_SAMPLER;
    case SURV_DESCRIPTOR_UNIFORM_BUFFER: return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    default: return VK_DESCRIPTOR_TYPE_MAX_ENUM;
    }
}
static const VkFormat convertVertexFormat(enum SurvVertexFormat format) {
    switch ( format ) {
    case SURV_VERTEX_FLOAT: return VK_FORMAT_R32_SFLOAT;
    case SURV_VERTEX_VEC2: return VK_FORMAT_R32G32_SFLOAT;
    case SURV_VERTEX_VEC3: return VK_FORMAT_R32G32B32_SFLOAT;
    case SURV_VERTEX_VEC4: return VK_FORMAT_R32G32B32A32_SFLOAT;
    case SURV_VERTEX_INT: return VK_FORMAT_R32_SINT;
    case SURV_VERTEX_UINT: return VK_FORMAT_R32_UINT;
    case SURV_VERTEX_RGBA8: return VK_FORMAT_R8G8B8A8_UNORM;
    default: return VK_FORMAT_UNDEFINED;
    }
}

static VkVertexInputRate convertVertexInputRate(enum SurvVertexInputRate rate) {
    return (VkVertexInputRate) rate;
}

SurvMaterial* survRCreateMaterial( void ) {
    return calloc(1, sizeof(SurvMaterial));
}

/*!
    \brief make shader stage list
    \brief[in]  modules         Shaders
    \brief[in]  entry_points    Entry points
    \brief[in]  stagebits       in-engine stages
    \brief[out] pstages         Stages
    \brief[in] count           Stage count
    \retval 0 OK
    \retval -1 FAIL
*/
static int makeShaderStages(
    const VkShaderModule* modules,
    const char** entry_points,
    const enum SurvShaderStageBits* stagebits,
    VkPipelineShaderStageCreateInfo** pstages,
    usize count
) {
    if (modules == NULL         ||
        entry_points == NULL    ||
        stagebits == NULL       ||
        pstages == NULL         ||
        count == 0
    )
        return FAIL;
    
    *pstages = calloc( count, sizeof(VkPipelineShaderStageCreateInfo));
    if (!*pstages) {
        return FAIL;
    }
    for (usize i = 0; i < count; i++) {
        (*pstages)[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        (*pstages)[i].stage = convertStage(stagebits[i]);
        (*pstages)[i].module = modules[i];
        (*pstages)[i].pName = entry_points[i];
    }
    return OK;
}

int survRSetVertexBindings ( SurvVertexBinding* bindings, usize count ) {
    if (bindings == NULL || count == 0) return FAIL;
    if (vert_bindings != NULL || vert_binding_count != 0) {
        free(vert_bindings);
        vert_bindings = NULL;
        vert_binding_count = 0;
    }
    vert_bindings = calloc(count, sizeof(VkVertexInputBindingDescription));
    vert_binding_count = count;
    for (usize i = 0; i < count; i++) {
        vert_bindings[i].binding = bindings[i].binding;
        vert_bindings[i].stride = bindings[i].stride;
        vert_bindings[i].inputRate = convertVertexInputRate(bindings[i].rate);
    }
    return OK;
}
int survRSetVertexAttributes ( SurvVertexAttribute* attrs, usize count ) {
    if ( attrs == NULL || count == 0) return FAIL;
    if (vert_attributes != NULL || vert_attribute_count != 0) {
        free(vert_attributes);
        vert_attributes = NULL;
        vert_attribute_count = 0;
    }
    vert_attributes = calloc(count, sizeof(VkVertexInputAttributeDescription));
    vert_attribute_count = count;
    for (usize i = 0; i < count; i++) {
        vert_attributes[i].binding = attrs[i].binding;
        vert_attributes[i].location = attrs[i].location;
        vert_attributes[i].format = convertVertexFormat(attrs[i].format);
        vert_attributes[i].offset = attrs[i].offset;
    }
    return OK;
}
static VkShaderModule createShaderModule(VkDevice device, const char* code, usize size) {
    if (code == NULL || size == 0 || size % 4 != 0) return VK_NULL_HANDLE;

    VkShaderModuleCreateInfo info = {
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .codeSize = size,
        .pCode = (const u32*)code
    };
    VkShaderModule module = VK_NULL_HANDLE;
    if (vkCreateShaderModule(device, &info, NULL, &module) != VK_SUCCESS)
        return VK_NULL_HANDLE;
    return module;
}
static void destroyShaders(VkShaderModule* shaders, u32 shader_count) {
    for (usize i = 0; i < shader_count; i++) {
        if (shaders[i] != VK_NULL_HANDLE) {
            vkDestroyShaderModule(getRenderEngine()->device, shaders[i], NULL);
            shaders[i] = VK_NULL_HANDLE;
        }
    }
}


static int setShader(VkShaderModule* modules, usize idx, const File file) {
    if (!modules) return FAIL;
    modules[idx] = createShaderModule(getRenderEngine()->device, (const char*) file.bytes, file.length);
    if (modules[idx] == VK_NULL_HANDLE) {
        destroyShaders(modules, idx);
        return FAIL;
    }
    return OK;
}

static int createPipeline(
    VkFormat* formats,
    u32 format_count,
    const VkShaderModule* modules,
    const char** entry_points,
    const enum SurvShaderStageBits* stagebits,
    u32 module_count,
    SurvMaterial* material
) {
    VkPipelineVertexInputStateCreateInfo pvisci = createPipelineVertexInputStateInfo(
        vert_bindings,      vert_binding_count,
        vert_attributes,    vert_attribute_count
    );

    VkPipelineShaderStageCreateInfo* stages = NULL;
    if (makeShaderStages(
        modules, entry_points, stagebits,
        &stages,
        module_count
    ) != OK) {
        return FAIL;
    }
    VkPipelineRenderingCreateInfo rinfo = makePipelineRenderingInfo(formats, format_count);
    VkGraphicsPipelineCreateInfo info = makeGraphicsPipelineInfo(&rinfo, stages, module_count, &pvisci, material->pipeline_layout);


    VkPipeline pipeline = VK_NULL_HANDLE;
    VkResult res = vkCreateGraphicsPipelines(
        getRenderEngine()->device,
        VK_NULL_HANDLE,
        1, &info,
        NULL,
        &material->pipeline
    );
    free(stages);
    if (res != VK_SUCCESS) {
        material->pipeline = VK_NULL_HANDLE;
        return FAIL;
    }
    return OK;
}
int survRSetupMaterialShaderv(Window* window, SurvMaterial* material, usize count, Shader* shaders) {
    if (window == NULL || material == NULL || shaders == NULL || count == 0) return FAIL;
    int rc = OK;
    
    VkDevice device = getRenderEngine()->device;

    VkShaderModule* modules = calloc(count, sizeof(VkShaderModule));
    const char** entry_points = calloc (count, sizeof(const char*)); // Who owns funcname? Not me
    enum SurvShaderStageBits* stages = calloc (count, sizeof(enum SurvShaderStageBits));
    
    if (!modules) { rc = FAIL; goto fail; }
    if (!entry_points) { rc = FAIL; goto fail; }
    if (!stages) { rc = FAIL; goto fail; }
    if (!material) { rc = FAIL; goto fail; }


    for (usize i = 0; i < count; i++) {
        Shader shader = shaders[i];
        if (setShader(modules, i, shader.file) != OK) {
            rc = FAIL;
            goto fail;
        }
        entry_points[i] = shader.entryPoint;
        stages[i] = shader.stage;
    }
    VkPipelineLayoutCreateInfo layout_info = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .pNext = NULL,
    };
    if (material->set_layout != VK_NULL_HANDLE) {
        layout_info.pSetLayouts = &material->set_layout;
        layout_info.setLayoutCount = 1;
    }
    if (vkCreatePipelineLayout(device, &layout_info, NULL, &material->pipeline_layout) != VK_SUCCESS) {
        rc = FAIL;
        goto fail;
    }
    if (createPipeline(&window->format, 1, modules, entry_points, stages, count, material) != OK) {
        rc = FAIL;
        goto fail;
    }
fail:
    if (modules) destroyShaders(modules, count);
    if (modules) free(modules);
    if (entry_points) free(entry_points);
    if (stages) free(stages);
    return rc;
}
int survRSetupMaterialShader(Window* window, SurvMaterial* material, usize count, ...) {
    if (window == NULL || material == NULL || count == 0) return FAIL;
    Shader* shaderdata = calloc(count, sizeof(Shader));
    
    va_list args;
    va_start(args, count);
    for (usize i = 0; i < count; i++) {
        Shader shader = va_arg(args, Shader);
        shaderdata[i].entryPoint = shader.entryPoint;
        shaderdata[i].file.bytes = shader.file.bytes;
        shaderdata[i].file.length = shader.file.length;
        shaderdata[i].stage = shader.stage;
    }
    va_end(args);
    return survRSetupMaterialShaderv(window, material, count, shaderdata);
}
int survRSetupMaterialBindingv(
    Window* window,
    SurvMaterial* material,
    usize count,
    SurvMaterialBinding* bindings
) {
    if (getRenderEngine()->descriptor_pool == VK_NULL_HANDLE || getRenderEngine()->device == VK_NULL_HANDLE) return FAIL;
    if (window == NULL || material == NULL || bindings == NULL || count == 0) return FAIL;
    if (material->set_layout != VK_NULL_HANDLE || material->pipeline_layout != VK_NULL_HANDLE) return FAIL;
    int rc = OK;
    VkDescriptorSetLayoutBinding* binds = calloc(count, sizeof(VkDescriptorSetLayoutBinding));
    if (!binds) return FAIL;
    
    for (int i = 0; i < count; i++) {
        binds[i].binding = bindings[i].binding;
        binds[i].descriptorType = convertType(bindings[i].type);
        binds[i].descriptorCount = 1;
        binds[i].stageFlags = convertStage(bindings[i].stage);
        binds[i].pImmutableSamplers = NULL;
    }

    const VkDescriptorSetLayoutCreateInfo layout_create_info = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .pNext = NULL,
        .pBindings = binds,
        .bindingCount = count,
        .flags = 0,
    };
    if (vkCreateDescriptorSetLayout(
        getRenderEngine()->device,
        &layout_create_info,
        NULL,
        &material->set_layout
    ) != VK_SUCCESS) {
        rc = FAIL;
        goto fail;
    }
    free(binds);
    VkDescriptorSetAllocateInfo ds_allocate_info = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .pNext = NULL,
        .descriptorPool = getRenderEngine()->descriptor_pool,
        .descriptorSetCount = 1,
        .pSetLayouts = &material->set_layout,
    };
    if (vkAllocateDescriptorSets(
        getRenderEngine()->device,
        &ds_allocate_info,
        &material->set
    ) != VK_SUCCESS) { rc = FAIL; goto fail;}
fail:
    if (rc == FAIL) {
        if (material->set_layout != VK_NULL_HANDLE) vkDestroyDescriptorSetLayout(
            getRenderEngine()->device,
            material->set_layout,
            NULL
        );
    }
    return rc;
}

int survRSetupMaterialBinding(
    Window* window,
    SurvMaterial* material,
    usize count, ...
) {
    if (material == NULL || count == 0) return FAIL;
    SurvMaterialBinding* bindings = calloc(count, sizeof(SurvMaterialBinding));
    
    va_list args;
    va_start(args, count);
    for (usize i = 0; i < count; i++) {
        SurvMaterialBinding binding = va_arg(args, SurvMaterialBinding);
        bindings[i].binding = binding.binding;
        bindings[i].type = binding.type;
        bindings[i].stage = binding.stage;
    }
    va_end(args);
    return survRSetupMaterialBindingv(window, material, count, bindings);
}

int survRSetCurrentMaterial(Window* window, SurvMaterial* material) {
    if (!window) return FAIL;
    window->current_material = material;
    return OK;
}
int survRMaterialSetUniform(
    SurvMaterial* material,
    u32 binding,
    SurvVertexBuffer* buffer,
    usize offset,
    usize range
) {
    if (getRenderEngine()->device == VK_NULL_HANDLE) return FAIL;
    VkDevice device = getRenderEngine()->device;
    if (material == NULL || buffer == NULL || range == 0 || offset + range > buffer->capacity) return FAIL;
    if (material->set == VK_NULL_HANDLE) return FAIL;
    VkDescriptorBufferInfo dbi = { buffer->buffer, offset, range };
    VkWriteDescriptorSet wds = {
        .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .pNext = NULL,
        .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
        .dstSet = material->set,
        .dstBinding = binding,
        .descriptorCount = 1,
        .pBufferInfo = &dbi,
    };
    vkUpdateDescriptorSets(device, 1, &wds, 0, NULL);

    return OK;
}

int survRMaterialSetTexture (
    SurvMaterial* material,
    u32 binding,
    SurvTexture* texture
) {
    if (getRenderEngine()->device == VK_NULL_HANDLE) return FAIL;
    VkDevice device = getRenderEngine()->device;
    if (material == NULL || texture == NULL) return FAIL;
    if (material->set == VK_NULL_HANDLE) return FAIL;
    if (texture->sampler == VK_NULL_HANDLE ||
        texture->image_view == VK_NULL_HANDLE
    ) return FAIL;

    VkDescriptorImageInfo dii = {
        .sampler = texture->sampler,
        .imageView = texture->image_view,
        .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
     };
    VkWriteDescriptorSet wds = {
        .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .pNext = NULL,
        .dstSet = material->set,
        .dstBinding = binding,
        .dstArrayElement = 0,
        .descriptorCount = 1,
        .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
        .pImageInfo = &dii,
    };
    vkUpdateDescriptorSets(device, 1, &wds, 0, NULL);
    return OK;
}
void survRDestroyMaterial(SurvMaterial* material) {
    if (!material) return;
    VkDevice device = getRenderEngine()->device;
    VkDescriptorPool pool = getRenderEngine()->descriptor_pool;

    if (material->set != VK_NULL_HANDLE) vkFreeDescriptorSets(device, pool, 1, &material->set);
    if (material->set_layout != VK_NULL_HANDLE) vkDestroyDescriptorSetLayout(device, material->set_layout, NULL);
    if (material->pipeline != VK_NULL_HANDLE) vkDestroyPipeline(device, material->pipeline, NULL);
    if (material->pipeline_layout != VK_NULL_HANDLE) vkDestroyPipelineLayout(device, material->pipeline_layout, NULL);
    free(material);
}
