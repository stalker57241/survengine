#include "surv/core.h"
#include "surv/common.h"

#include "surv/render/texture.h"
#include "surv/render/window.h"
#include "surv/render/shader.h"
#include "surv/render/shaderprogram.h"
#include "surv/render/renderobject.h"
#include "cglm/struct.h"
#include <stddef.h>

typedef struct {
    window_t window;
    shaderprogram_t program;
    renderobject_t triangle;
	texture_t texture;

    float angle;
    float time_acc;
    vec3s pos;
    vec3s campos;
} TriangleSceneData;

typedef struct {
    vec3s pos;
	vec2s uv;
    vec3s color;
} Vertex;

static TriangleSceneData state;

static void onInit ( Payload* payload ) {
	TriangleSceneData* data = payload->ptr;

	data->angle = 0.0f;
	data->time_acc = 0.0f;
	data->pos = (vec3s){{ 0.0f, 0.0f, 0.0f }};
	data->campos = (vec3s){{ 0.0f, 0.0f, 3.0f }};

	shader_t vs = survReadShader ( data->window, "triangle.vertex.glsl", SHADER_TYPE_VERTEX );
	shader_t fs = survReadShader ( data->window, "triangle.fragment.glsl", SHADER_TYPE_FRAGMENT );

	data->program = survCreateProgramFrom ( data->window, 2, vs, fs );
	data->program = survCreateProgramFrom ( data->window, 2, vs, fs );
	if ( vs == 0 || fs == 0 || data->program == 0 ) {
		survStopPlay ( );
		return;
	}
	survDestroyShader ( data->window, vs );
	survDestroyShader ( data->window, fs );
	survDestroyShader ( data->window, vs );
	survDestroyShader ( data->window, fs );

	static const Vertex vertices[] = {
		{ { -0.5f, -0.5f, 0.0f }, {0.0f, 0.0f}, { 1.0f, 0.0f, 0.0f } },
		{ {  0.5f, -0.5f, 0.0f }, {1.0f, 0.0f}, { 0.0f, 1.0f, 0.0f } },
		{ {  0.0f,  0.5f, 0.0f }, {0.5f, 1.0f}, { 0.0f, 0.0f, 1.0f } },
	};

	static const vertexattrib_t attribs[] = {
		{ 0, 3, SURV_TYPE_FLOAT, false, offsetof ( Vertex, pos )	},
		{ 1, 2, SURV_TYPE_FLOAT, false, offsetof ( Vertex, uv )		},
		{ 2, 3, SURV_TYPE_FLOAT, false, offsetof ( Vertex, color )	},
	};

	survSpawnRenderObject ( &data->triangle, data->window );
	survRenderObjectSetData ( 
	survSpawnRenderObject ( &data->triangle, data->window );
	survRenderObjectSetData ( 
		data->window,
		data->triangle,
		vertices,
		sizeof ( Vertex ),
		sizeof ( vertices ) / sizeof ( Vertex ),
		NULL,
		0,
		attribs,
		sizeof ( attribs ) / sizeof ( vertexattrib_t ),
		SURV_DRAW_TRIANGLES,
		SURV_USAGE_STATIC_DRAW
	);
	survSpawnTextureFromFile(
	survSpawnTextureFromFile(
		&data->texture, data->window, "testpic.png",
		SURV_FILTER_NEAREST,
		SURV_WRAP_REPEAT
	);
}

static void onUpdate ( Payload* payload ) {
	TriangleSceneData* data = (TriangleSceneData*)payload->ptr;

	if ( survWindowShouldClose ( data->window ) ) {
	if ( survWindowShouldClose ( data->window ) ) {
		survStopPlay ( );
		return;
	}

	float dt = (float) payload->delta;
	data->time_acc += dt;
	data->angle += glm_rad ( 90.0f ) * dt;
	data->pos.x = sinf ( data->time_acc * 2.0f ) * 1.2f;
}

static void onRender ( Payload* payload ) {
	TriangleSceneData* data = (TriangleSceneData*)payload->ptr;

	mat4s model = glms_mat4_identity ( );
	model = glms_translate ( model, data->pos );
	model = glms_rotate_y ( model, data->angle );

	mat4s view = glms_lookat (
		data->campos,
		(vec3s){{ 0.0f, 0.0f, 0.0f }},
		(vec3s){{ 0.0f, 1.0f, 0.0f }}
	);
	mat4s proj = glms_perspective ( glm_rad ( 60.0f ), (float)DEFAULT_WIDTH / (float)DEFAULT_HEIGHT, 0.1f, 100.0f );
	survTextureBind ( data->window, data->texture, 0 );
	survSpSetInt  ( data->window, data->program, "u_Texture", 0 );
	survSpSetMat4 ( data->window, data->program, "u_Model",      (const float*)model.raw );
	survSpSetMat4 ( data->window, data->program, "u_View",       (const float*)view.raw );
	survSpSetMat4 ( data->window, data->program, "u_Projection", (const float*)proj.raw );


	survRenderObjectDraw ( data->window, data->triangle, data->program );
	survRenderObjectDraw ( data->window, data->triangle, data->program );
}

static void onTerminate ( Payload* payload ) {
	TriangleSceneData* data = (TriangleSceneData*)payload->ptr;

	survDropRenderObject ( data->window, data->triangle );
	survDestroyProgram ( data->window, data->program );
	survDestroyWindow ( data->window );
	survDropRenderObject ( data->window, data->triangle );
	survDestroyProgram ( data->window, data->program );
	survDestroyWindow ( data->window );
}

static const Scene game = {
	.payload = &state,
	.init = onInit,
	.update = onUpdate,
	.render = onRender,
	.terminate = onTerminate,
};


int preinit ( void ) {
	survSetTitle ( "Triangle test - Surv Engine" );
	survLoadScene ( &game );
	return OK;
}

void postterminate ( void ) { /* PLACEHOLDER */ }