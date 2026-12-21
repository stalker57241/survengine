# Surv Engine

Game engine for 2D/3D games on C, using GLFW+OpenGL+CGLM stack.

# Quick start

Attach engine as subdirectory in your `CMakeLists.txt`
```cmake
cmake_minimum_required(VERSION 3.10)
project(my_game LANGUAGES C)

add_subdirectory(path/to/surv)

add_executable(my_game loader.c)
target_link_libraries(my_game PRIVATE surv)
```

# Example: Spinning triangle

Engine core controls gameloop itself. Application must implement function `preinit` and load scene using `survLoadScene`. Actually, graphical frontend not required.

## Shaders

**`triangle.vertex.glsl`**
```glsl
#version 330 core
layout (location = 0) in vec3 a_Pos;
layout (location = 1) in vec3 a_Color;

uniform mat4 u_Model;
uniform mat4 u_View;
uniform mat4 u_Projection;

out vec3 v_Color;

void main() {
    v_Color = a_Color;
    gl_Position = u_Projection * u_View * u_Model * vec4(a_Pos, 1.0);
}
```

**`triangle.fragment.glsl`**
```glsl
#version 330 core
in vec3 v_Color;
out vec4 FragColor;

void main() {
    FragColor = vec4(v_Color, 1.0);
}
```

## Scene code
**loader.c**
```C
#include <stddef.h>
#include <stdbool.h>
#include <cglm/struct.h>

#include "surv/core.h"
#include "surv/common.h"
#include "surv/render/window.h"
#include "surv/render/shader.h"
#include "surv/render/shaderprogram.h"
#include "surv/render/renderobject.h"

typedef struct {
    window_t window;
    shaderprogram_t program;
    renderobject_t triangle;

    float angle;
    vec3s campos;
} GameState;

typedef struct {
    float pos[3];
    float color[3];
} Vertex;

static GameState state;

static void onInit ( Payload* payload ) {
    GameState* data = payload->ptr;
    data->angle  = 0.0f;
    data->campos = (vec3s){{ 0.0f, 0.0f, 3.0f }};

    // Compilation and linkage of shader program
    shader_t vs = srvReadShader ( data->window, "triangle.vertex.glsl", SHADER_TYPE_VERTEX );
    shader_t fs = srvReadShader ( data->window, "triangle.fragment.glsl", SHADER_TYPE_FRAGMENT );
    data->program = srvCreateProgramFrom ( data->window, 2, vs, fs );
    srvDestroyShader ( data->window, vs );
    srvDestroyShader ( data->window, fs );

    // Geometry, and colors of vertices
    static const Vertex vertices[] = {
        { { -0.5f, -0.5f, 0.0f }, { 1.0f, 0.0f, 0.0f } },
        { {  0.5f, -0.5f, 0.0f }, { 0.0f, 1.0f, 0.0f } },
        { {  0.0f,  0.5f, 0.0f }, { 0.0f, 0.0f, 1.0f } },
    };

    static const vertexattrib_t attribs[] = {
        { 0, 3, SURV_TYPE_FLOAT, false, offsetof ( Vertex, pos ) },
        { 1, 3, SURV_TYPE_FLOAT, false, offsetof ( Vertex, color ) },
    };

    srvSpawnRenderObject ( &data->triangle, data->window );
    srvRenderObjectSetData (
        data->window, data->triangle,
        vertices, sizeof ( Vertex ), 3,
        NULL, 0,
        attribs, 2,
        SURV_DRAW_TRIANGLES, SURV_USAGE_STATIC_DRAW
    );
}

static void onUpdate ( Payload* payload ) {
    GameState* data = payload->ptr;

    if ( srvWindowShouldClose ( data->window ) ) {
        survStopPlay ( );
        return;
    }

    // Spinning 90 degrees per second
    data->angle += glm_rad ( 90.0f ) * (float)payload->delta;
}

static void onRender ( Payload* payload ) {
    GameState* data = payload->ptr;

    mat4s model = glms_rotate_y ( glms_mat4_identity ( ), data->angle );
    mat4s view  = glms_lookat ( data->campos, (vec3s){{ 0.0f, 0.0f, 0.0f }}, (vec3s){{ 0.0f, 1.0f, 0.0f }} );
    mat4s proj  = glms_perspective ( glm_rad ( 60.0f ), (float)DEFAULT_WIDTH / (float)DEFAULT_HEIGHT, 0.1f, 100.0f );

    srvWindowClear ( data->window );

    spSetMat4 ( data->window, data->program, "u_Model",      (const float*)model.raw );
    spSetMat4 ( data->window, data->program, "u_View",       (const float*)view.raw );
    spSetMat4 ( data->window, data->program, "u_Projection", (const float*)proj.raw );

    srvRenderObjectDraw ( data->window, data->triangle, data->program );
    srvWindowSwapBuffers ( data->window );
}

static void onTerminate ( Payload* payload ) {
    GameState* data = payload->ptr;

    srvDropRenderObject ( data->window, data->triangle );
    srvDestroyProgram ( data->window, data->program );
    srvDestroyWindow ( data->window );
}

static const Scene main_scene = {
    .payload   = &state,
    .init      = onInit,
    .update    = onUpdate,
    .render    = onRender,
    .terminate = onTerminate,
};

int preinit ( void ) {
    if ( srvWindowSpawn ( &state.window, "SurvEngine Example" ) != OK ) {
        return FAIL;
    }
    survLoadScene ( &main_scene );
    return OK;
}
```

## Links

- [`triangle test` loader](examples/triangletest/loader.c)
- [`cglm`](https://github.com/recp/cglm)
- [`glfw`](https://github.com/glfw/glfw)
- [`glad-gl`](https://gen.glad.sh)
