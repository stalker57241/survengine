#ifndef SURV_MATERIAL_H
#define SURV_MATERIAL_H

#include "surv/common.h"
#include "surv/file.h"
#include "surv/render/window.h"
#include "surv/render/buffer.h"
#include "surv/render/texture.h"
typedef struct SurvMaterial SurvMaterial;

typedef struct {
    enum SurvShaderStageBits {
        SURV_SHADER_STAGE_VERTEX_BIT                    = 1 << 0,
        SURV_SHADER_STAGE_TESSELLATION_CONTROL_BIT      = 1 << 1,
        SURV_SHADER_STAGE_TESSELLATION_EVALUATION_BIT   = 1 << 2,
        SURV_SHADER_STAGE_GEOMETRY_BIT                  = 1 << 3,
        SURV_SHADER_STAGE_FRAGMENT_BIT                  = 1 << 4,
        SURV_SHADER_STAGE_COMPUTE_BIT                   = 1 << 5,
    } stage;
    const char* entryPoint;
    File file;
} Shader;

typedef struct {
    u32 binding;
    enum SurvDescriptorType {
        SURV_DESCRIPTOR_UNIFORM_BUFFER,
        SURV_DESCRIPTOR_SAMPLER,
    } type;
    enum SurvShaderStageBits stage;
} SurvMaterialBinding;

#define SHADER_MAX 1024

#ifdef __cplusplus
extern "C" {
#endif

// ... = struct Shader s1, struct Shader s2 ... struct Shader s(count-1)
SurvMaterial* survRCreateMaterial( void );


int survRSetupMaterialShader(Window* window, SurvMaterial* material, usize count, ...);
int survRSetupMaterialShaderv(Window* window, SurvMaterial* material, usize count, Shader* shaders);

int survRSetupMaterialBinding(Window* window, SurvMaterial* material, usize count, ...);
int survRSetupMaterialBindingv(Window* window, SurvMaterial* material, usize count, SurvMaterialBinding* bindings);

int survRSetCurrentMaterial(Window* window, SurvMaterial* material);
void survRDestroyMaterial(SurvMaterial* material);
int survRMaterialSetUniform(
    SurvMaterial* material,
    u32 binding,
    SurvVertexBuffer* buffer,
    usize offset,
    usize range
);
int survRMaterialSetTexture (
    SurvMaterial*,
    u32 binding,
    SurvTexture*
);
#ifdef __cplusplus
}
#endif

#endif /* SURV_MATERIAL_H */