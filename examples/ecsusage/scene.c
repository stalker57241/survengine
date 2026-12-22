#include <stddef.h>
#include <stdio.h>

#include "surv/core.h"
#include "surv/render/shader.h"
#include "surv/render/shaderprogram.h"
#include "surv/render/renderobject.h"

#include "cglm/struct.h"

#include "freeecs/ref.h"
#include "freeecs/component.h"
#include "freeecs/entitystore.h"
#include "freeecs/system.h"

enum Stage {
	STAGE_RENDER
};

typedef struct {
	ref_t entstore;
	vec3s campos;
} State;

State state;

typedef struct {
	vec2s position;
	vec2s uv;
} Vertex;

enum ModelType {
	PANEL_MODEL = 1,
};

typedef struct {
	const char* vshader_path;
	const char* fshader_path;
	enum DrawMode mode;
	int vertex_count;
	const Vertex* vertices;
	unsigned int attrib_count;
	vertexattrib_t* attribs;
} Model;
const Vertex panel[4] = {
	/* POSITION	*/
	{ {0.0f, 0.0f} },
	{ {1.0f, 0.0f} },
	{ {0.0f, 1.0f} },
	{ {1.0f, 1.0f} },
};
const Model models[] = {
	[PANEL_MODEL - 1] = {
		"plane.vertex.glsl",
		"plane.fragment.glsl",
		SURV_DRAW_TRIANGLE_STRIP,
		4, panel,
		1, (vertexattrib_t[]) {
			{ 0, 2, SURV_TYPE_FLOAT, false, offsetof ( Vertex, position )},
		}
	},
};

struct EntityModel {
	enum ModelType type;
	window_t window;
	renderobject_t object;
	shaderprogram_t program;
};

struct Vector {
	float x, y;
};

static void entityModelCreate ( void* mem, void* pl ) {
	if ( !mem ) return;
	struct EntityModel* obj = mem;
	struct EntityModel* objpl = pl;
	if ( pl ) {
		obj->type = objpl->type;
		obj->window = objpl->window;
		obj->object = objpl->object;
		obj->program = objpl->program;
	} else {
		obj->type = 0;
	}
}
static void vectorCreate ( void* mem, void* pl) {
	if ( !mem ) return;
	struct Vector* posmem = mem;
	struct Vector* pospl = pl;
	if (pl) {
		posmem->x = pospl->x;
		posmem->y = pospl->y;
	} else { 
		posmem->x = 0;
		posmem->y = 0;
	}
}
struct ComponentMeta entityModelMeta = {
	.create = entityModelCreate,
	.size = sizeof ( struct EntityModel )
};

struct ComponentMeta vectorMeta = {
	.create = vectorCreate,
	.size = sizeof ( struct Vector )
};

static component_t entity_model_comp;
static component_t position_comp;
static component_t size_comp;

static ref_t spawnPanel ( window_t window, ref_t store, float x, float y, float w, float h ) {
	ref_t entity = spawnEntity ( store );
	renderobject_t robj = 0;
	shader_t vs, fs;
	vs = survReadShader ( window, models[PANEL_MODEL - 1].vshader_path, SHADER_TYPE_VERTEX);
	fs = survReadShader ( window, models[PANEL_MODEL - 1].fshader_path, SHADER_TYPE_FRAGMENT);
	shaderprogram_t program = survCreateProgramFrom( window, 2, vs, fs );
	
	survDestroyShader ( window, vs );
	survDestroyShader ( window, fs );

	survSpawnRenderObject(&robj, window);
	survRenderObjectSetData ( 
		window,
		robj,
		models[PANEL_MODEL - 1].vertices,
		sizeof(Vertex),
		models[PANEL_MODEL - 1].vertex_count,
		NULL,
		0,
		models[PANEL_MODEL - 1].attribs,
		models[PANEL_MODEL - 1].attrib_count,
		models[PANEL_MODEL - 1].mode,
		SURV_USAGE_STATIC_DRAW
	);
	const struct EntityModel model = {
		.type = PANEL_MODEL,
		.window = window,
		.object = robj,
		.program = program
	};
	const struct Vector pos = {x, y};
	const struct Vector size = {w, h};

	entityAddComponent ( entity, entity_model_comp, &model );
	entityAddComponent ( entity, position_comp, &pos );
	entityAddComponent ( entity, size_comp, &size );
	return entity;
}

static void renderSystem ( ref_t entity, void** components, void* payload ) {
	State* state = payload;
	printf ( "renderSystem\n" );
	struct EntityModel* type = components[0];
	struct Vector* position = components[1];
	struct Vector* size = components[2];

	vec3s pos = { position->x, position->y, 0.0 };
	vec3s sz = { size->x, size->y, 1.0 };
	mat4s model = glms_mat4_identity ( );
	model = glms_translate ( model,  pos );
	model = glms_scale ( model, sz );

	mat4s view = glms_lookat (
		state->campos,
		(vec3s){{ 0.0f, 0.0f, 0.0f }},
		(vec3s){{ 0.0f, 1.0f, 0.0f }}
	);
	mat4s proj = glms_perspective ( glm_rad ( 60.0f ), (float)DEFAULT_WIDTH / (float)DEFAULT_HEIGHT, 0.1f, 100.0f );
	survSpSetMat4 ( type->window, type->program, "u_Model",      (const float*)model.raw );
	survSpSetMat4 ( type->window, type->program, "u_View", (const float*)view.raw );
	survSpSetMat4 ( type->window, type->program, "u_Projection", (const float*)proj.raw );

	survRenderObjectDraw ( type->window, type->object, type->program );
}

static void onInit ( Payload* pl ) {
	State* st = pl->ptr;
	st->campos = (vec3s){{ 0.0f, 0.0f, 3.0f }};
	entity_model_comp = componentRegister ( &entityModelMeta );
	position_comp = componentRegister ( &vectorMeta );
	size_comp = componentRegister ( &vectorMeta );

	st->entstore = storeInit ( (struct StoreConfiguration) {
		.component_count = 3,
		.components = (component_t[]) { entity_model_comp, position_comp, size_comp },
		.entity_capacity = 512
	} );

/* PLAYGROUND */
#define OFFSET_X -2.0f
#define OFFSET_Y -2.0f

#define WIDTH 3
#define HEIGHT 3

	for (char i = 0; i < 9; i++) {
		spawnPanel ( pl->rootwin, st->entstore, (i % WIDTH) * 1.0f + OFFSET_X, (i / HEIGHT % WIDTH) * 1.0f + OFFSET_Y, 1.0f, 1.0f );
	}

	systemRegister ( (struct System) {
		.stageidx = STAGE_RENDER,
		.count = 3,
		.req = (component_t[]) { entity_model_comp, position_comp, size_comp },
		.fn = renderSystem
	}, st );
}

static void onRender ( Payload* pl ) {
	State* st = pl->ptr;

	systemsUpdate ( STAGE_RENDER, st->entstore.store );
}

static void onTerminate ( Payload* pl ) {
	State* st = pl->ptr;
	storeDestroy ( st->entstore );
}

static void onUpdate ( Payload* pl ) {
	if ( survWindowShouldClose ( pl->rootwin ) ) {
		survStopPlay ( );
		return;
	}
}
Scene Game = {
	.payload = &state,
	.init = onInit,
	.render = onRender,
	.update = onUpdate,
	.terminate = onTerminate
};