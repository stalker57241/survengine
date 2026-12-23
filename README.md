# Surv Engine

[![CMake on multiple platforms](https://github.com/stalker57241/survengine/actions/workflows/cmake-multi-platform.yml/badge.svg?branch=root)](https://github.com/stalker57241/survengine/actions/workflows/cmake-multi-platform.yml)
[![License](https://img.shields.io/badge/License-MIT-blue)](LICENSE)
[![Done | 11 / 27](https://img.shields.io/badge/Done-10%2F17-green)](#engine-progress)

Game engine for 2D/3D games on C, using GLFW+OpenGL+CGLM stack.

## Engine progress

- [x] Mainloop processing
- [x] Window management (Using [`GLFW`](https://github.com/glfw/glfw))
- [x] Render system (Using [`GLAD`](https://gen.glad.sh))
    - [x] Basic triangle-by-triangle render
    - [x] Shader programs applying
    - [x] Mesh instancing support
    - [ ] Vulkan support
- [x] Texture loading (Using [`stb_image`](https://github.com/nothings/stb))
- [x] Matrix processing (Using [`cglm`](https://github.com/recp/cglm))
- [ ] File management (Partially)
    - [ ] Shader reading
        - [x] Basic reading
        - [ ] Using [`stb_include`](https://github.com/nothings/stb/blob/master/stb_include.h)
    - [x] Texture reading
    - [ ] Archive reading
    - [ ] dynamic link library reading
- [ ] Physics engine
- [ ] Sound engine
- [ ] Engine documentation
    - [ ] Write `API.md`
    - [ ] Write documentation commentaries to public functions
    - [ ] Write documentation commentaries to internal functions
- [ ] Camera instance (Partially)
    - [x] Raw camera matrices (Can be produced using cglm)
    - [ ] Camera instance
- [ ] Make graphics part optional (To detach window render subsystem and attach TUI subsystem optionally)
    - [ ] Integrate with graphics part of [crawl_engine](https://github.com/stalker57241/crawl_engine)

## Quick start

Attach engine as subdirectory in your `CMakeLists.txt`
```cmake
cmake_minimum_required(VERSION 3.10)
project(my_game LANGUAGES C)

add_subdirectory(path/to/surv)

add_executable(my_game loader.c)
target_link_libraries(my_game PRIVATE surv)
```

## Example: Spinning triangle

Engine core controls gameloop itself. Application must implement function `preinit` and load scene using `survLoadScene`. Actually, graphical frontend not required.

### Shaders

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

### Scene code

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

static void onInit ( Payload* pl ) {
    /* Getting our payload (See main_scene::payload) */
    GameState* data = pl->ptr;

    /* Setup state */
    data->angle = 0.0f;
    data->campos = (vec3s){{ 0.0f, 0.0f, 3.0f }};

    // Compilation and linkage of shader program
    shader_t vs = survReadShader ( pl->rootwin, "triangle.vertex.glsl", SHADER_TYPE_VERTEX );
    shader_t fs = survReadShader ( pl->rootwin, "triangle.fragment.glsl", SHADER_TYPE_FRAGMENT );

    /* Make your shader program program from whatever you want shaders */
    data->program = survCreateProgramFrom ( pl->rootwin, 2, vs, fs );
    
    /* Don't forget to cleanup your shaders */
    survDestroyShader ( pl->rootwin, vs );
    survDestroyShader ( pl->rootwin, fs );

    // Define your own 
    static const Vertex vertices[] = {
        { { -0.5f, -0.5f, 0.0f }, { 1.0f, 0.0f, 0.0f } },
        { {  0.5f, -0.5f, 0.0f }, { 0.0f, 1.0f, 0.0f } },
        { {  0.0f,  0.5f, 0.0f }, { 0.0f, 0.0f, 1.0f } },
    };
    
    /* Attributes for render object: */
    /* Matches `layout (location=locid) in ...` at shaders */
    static const vertexattrib_t attribs[] = {
        { 0, 3, SURV_TYPE_FLOAT, false, offsetof ( Vertex, pos ) },
        { 1, 3, SURV_TYPE_FLOAT, false, offsetof ( Vertex, color ) },
    };
    /* offsetof to get stride of attrib data in array buffer */

    /* Make your own triangle */
    survSpawnRenderObject ( &data->triangle, pl->rootwin );
    survRenderObjectSetData (
        pl->rootwin, data->triangle,
        vertices, sizeof ( Vertex ), 3,
        NULL, 0,
        attribs, 2,
        SURV_DRAW_TRIANGLES, SURV_USAGE_STATIC_DRAW
    );
}

static void onUpdate ( Payload* pl ) {
    GameState* data = pl->ptr;

    if ( survWindowShouldClose ( pl->rootwin ) ) {
        survStopPlay ( );
        return;
    }

    // Spinning 90 degrees per second
    data->angle += glm_rad ( 90.0f ) * (float)pl->delta;
}

static void onRender ( Payload* pl ) {
    GameState* data = pl->ptr;

    mat4s model = glms_rotate_y ( glms_mat4_identity ( ), data->angle );
    mat4s view  = glms_lookat ( data->campos, (vec3s){{ 0.0f, 0.0f, 0.0f }}, (vec3s){{ 0.0f, 1.0f, 0.0f }} );
    mat4s proj  = glms_perspective ( glm_rad ( 60.0f ), (float)DEFAULT_WIDTH / (float)DEFAULT_HEIGHT, 0.1f, 100.0f );

    survWindowClear ( pl->rootwin );

    /* Setting uniforms */
    survSpSetMat4 ( pl->rootwin, data->program, "u_Model",      (const float*)model.raw );
    survSpSetMat4 ( pl->rootwin, data->program, "u_View",       (const float*)view.raw );
    survSpSetMat4 ( pl->rootwin, data->program, "u_Projection", (const float*)proj.raw );

    survRenderObjectDraw ( pl->rootwin, data->triangle, data->program );
    survWindowSwapBuffers ( pl->rootwin );
}

static void onTerminate ( Payload* pl ) {
    GameState* data = pl->ptr;

    survDropRenderObject ( pl->rootwin, data->triangle );
    survDestroyProgram ( pl->rootwin, data->program );
    survDestroyWindow ( pl->rootwin );
}

static const Scene main_scene = {
    .payload   = &state, /* Appears into Payload::ptr */
    .init      = onInit,
    .update    = onUpdate,
    .render    = onRender,
    .terminate = onTerminate,
};

int preinit ( void ) {
    /* Initializes user-defined systems, loads current scene, sets title */
    survSetTitle ( "Example window" );
    survLoadScene ( &main_scene );
    return OK;
}

void postterminate ( void ) {
    /* PLACEHOLDER */
    /* For closing user-defined systems, which work all time along */
}
```

## Screenshots

### [Triangle test](examples/triangletest/loader.c)

![Screenshot0](docs/screenshot0.png)

### [ECS example](examples/ecsexample/loader.c)

![Screenshot1](docs/screenshot1.png)

![Screenshot2](docs/screenshot2.png)

## Links

- [`triangle test` loader](examples/triangletest/loader.c)
- [`cglm`](https://github.com/recp/cglm)
- [`glfw`](https://github.com/glfw/glfw)
- [`glad-gl`](https://gen.glad.sh)
- [`nothings/stb`, where I took `stb_image`](https://github.com/nothings/stb)
- [`freeecs`](https://github.com/stalker57241/freeecs)
