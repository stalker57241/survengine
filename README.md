# Surv Engine

[![License](https://img.shields.io/badge/License-MIT-blue)](LICENSE)

Game engine for 2D/3D games on C, using GLFW+OpenGL+CGLM stack.

## Engine progress

- [x] Mainloop processing
- [x] Window management (Using `SDL3`)
- [x] Render system (Using `Vulkan`)
    - [x] Basic triangle-by-triangle render
    - [x] Shader programs applying
    - [x] Mesh instancing support
    - [X] Vulkan support
- [x] Texture loading (Using [`stb_image`](https://github.com/nothings/stb))
- [x] Matrix processing (Using [`cglm`](https://github.com/recp/cglm))
- [ ] File management (Partially)
    - [X] Shader reading (Inlined)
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
#version 450 core
layout (location = 0) in vec3 a_Pos;
layout (location = 1) in vec3 a_Color;

layout (set = 0, binding = 0) uniform TriangleUBO {
	mat4 model;
	mat4 view;
	mat4 projection;
} ubo;
layout (location = 0) out vec3 v_Color;

void main() {
	v_Color = a_Color;
	mat4 m = ubo.projection * ubo.view * ubo.model;
	gl_Position = m * vec4(a_Pos, 1.0);
}
```

**`triangle.fragment.glsl`**

```glsl
#version 330 core
layout (location = 0) in vec3 v_Color;

layout (location = 0) out vec4 FragColor;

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
	SurvVertexBuffer* triangleubo;
	SurvVertexBuffer* trianglevbo;
	SurvMaterial* trianglemat;
	u32 vertexcount;

	float angle;
	float time_acc;
	vec3s pos;
	vec3s campos;
} TriangleSceneData;

typedef struct {
	vec3s pos;
	vec3s color;
} Vertex;

struct TriangleUBO {
	_Alignas(16) mat4s model;
	_Alignas(16) mat4s view;
	_Alignas(16) mat4s projection;
};

static TriangleSceneData state = {
	.trianglevbo = NULL,
	.triangleubo = NULL,
	.trianglemat = NULL,
	.vertexcount = 3,
};

static void setupParams (TriangleSceneData* data) {
	data->angle = 0.0f;
	data->time_acc = 0.0f;
	data->pos = (vec3s){{ 0.0f, 0.0f, 0.0f }};
	data->campos = (vec3s){{ 0.0f, 0.0f, 3.0f }};
}

static void onInit ( Payload* pl ) {
	/* Getting our payload (See main_scene::payload) */
	TriangleSceneData* data = payload->ptr;

	/* Setup state */
	setupParams(data);

	// Define your own 
	static const Vertex vertices[] = {
		{ { -0.5f, -0.5f, 0.0f }, { 1.0f, 0.0f, 0.0f } },
		{ {  0.5f, -0.5f, 0.0f }, { 0.0f, 1.0f, 0.0f } },
		{ {  0.0f,  0.5f, 0.0f }, { 0.0f, 0.0f, 1.0f } },
	};

	SurvVertexAttribute attrs[] = {
		{0, 0, SURV_VERTEX_VEC3, offsetof(Vertex, pos)},
		{1, 0, SURV_VERTEX_VEC3, offsetof(Vertex, color)},
	};
	survSetVertexAttributes(attrs, 2);
    
	static const SurvVertexBinding bind = {
		.binding = 0,
		.stride = sizeof(Vertex),
		.rate = SURV_INPUT_RATE_VERTEX
	};
    
	survSetVertexBindings(&bind, 1);
    
	data->trianglemat = survCreateMaterial();
    
	survSetupMaterialBinding ( payload->rootwin, data->trianglemat, 1,
		(SurvMaterialBinding) { 0, SURV_DESCRIPTOR_UNIFORM_BUFFER, SURV_SHADER_STAGE_VERTEX_BIT }
	);

	survSetupMaterialShader ( payload->rootwin, data->trianglemat, 2,
		(Shader) { SURV_SHADER_STAGE_VERTEX_BIT,	"main",	TRIANGLE_VERTEX		},
		(Shader) { SURV_SHADER_STAGE_FRAGMENT_BIT,	"main",	TRIANGLE_FRAGMENT	}
	);
    
	data->vertexcount = sizeof(vertices) / sizeof(Vertex);

	// ubo
	survBufferCreate(&data->triangleubo, sizeof(struct TriangleUBO), SURV_BUFFER_USAGE_UNIFORM | SURV_BUFFER_USAGE_WRITE);

	// VBO
	survBufferCreate(&data->trianglevbo, sizeof(vertices), SURV_BUFFER_USAGE_VERTEX | SURV_BUFFER_USAGE_WRITE);
	// Immediate writing vertices
	survBufferWrite(data->trianglevbo, vertices, 0, sizeof(vertices));

	survMaterialSetUniform(data->trianglemat, 0, data->triangleubo, 0, sizeof(struct TriangleUBO));
}

static void onUpdate ( Payload* pl ) {
	GameState* data = pl->ptr;
	// Spinning 90 degrees per second
	float dt = (float) payload->delta;
	data->time_acc += dt;
	data->angle += glm_rad ( 90.0f ) * dt;
	data->pos.x = sinf ( data->time_acc * 2.0f ) * 1.2f;
}

static void onRender ( Payload* pl ) {
	GameState* data = pl->ptr;

	mat4s model	= glms_rotate_y ( glms_mat4_identity ( ), data->angle );
	mat4s view	= glms_lookat ( data->campos, (vec3s){{ 0.0f, 0.0f, 0.0f }}, (vec3s){{ 0.0f, 1.0f, 0.0f }} );
	mat4s proj	= glms_perspective ( glm_rad ( 60.0f ), (float)DEFAULT_WIDTH / (float)DEFAULT_HEIGHT, 0.1f, 100.0f );

	struct TriangleUBO ubo = {
		.model		= model,
		.view		= view,
		.projection	= proj
	};

	survBufferWrite(data->triangleubo, &ubo, 0, sizeof(ubo));
    
	survSetCurrentMaterial(payload->rootwin, data->trianglemat);
	survDrawVertices(payload->rootwin, data->trianglevbo, data->vertexcount);
}

static void onTerminate ( Payload* pl ) {
	GameState* data = pl->ptr;

	survBufferDestroy(&data->trianglevbo);
	survBufferDestroy(&data->triangleubo);
	survDestroyMaterial(data->trianglemat);
	survDestroyTexture(&data->triangletex);
	data->trianglemat = NULL;
}

static const Scene main_scene = {
	.payload	= &state, /* Appears into Payload::ptr */
	.init		= onInit,
	.update		= onUpdate,
	.render		= onRender,
	.terminate	= onTerminate,
};

int preinit ( void ) {
	/* Initializes user-defined systems, loads current scene, sets title */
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
