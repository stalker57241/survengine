#include <stddef.h>
#include <stdio.h>

#include "surv/core.h"
#include "surv/render/shader.h"
#include "surv/render/shaderprogram.h"
#include "surv/render/renderobject.h"
#include "surv/render/ssbo.h"

#include "cglm/struct.h"

#include "freeecs/ref.h"
#include "freeecs/component.h"
#include "freeecs/entitystore.h"
#include "freeecs/system.h"

/* PLAYGROUND */
#define OFFSET_X -2.0f
#define OFFSET_Y -2.0f

#define WIDTH 4
#define HEIGHT 4

enum Stage {
	STAGE_RENDER
};

typedef struct {
	ref_t entstore;
	vec3s campos;
	ssbo_t panel;
	renderobject_t object;
	shaderprogram_t program;
} State;

State state;

typedef struct {
	vec2s position;
	vec2s uv;
} Vertex;

enum ModelType {
	PANEL_MODEL = 1,
};

union PanelData {
	struct {
		unsigned int x:2;
		unsigned int y:2;
		unsigned int z:2;
	};
	int raw;
};

typedef struct {
	int panel_count;
	union PanelData* panels;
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
Model model = {
	WIDTH * HEIGHT,
	NULL,
	"plane.vertex.glsl",
	"plane.fragment.glsl",
	SURV_DRAW_TRIANGLE_STRIP,
	4, panel,
	1, (vertexattrib_t[]) {
		{ 0, 2, SURV_TYPE_FLOAT, false, offsetof ( Vertex, position )},
	}
};

struct EntityModel {
	enum ModelType type;
	int idx;
	window_t window;
};

struct Vector {
	int x, y;
};

static void entityModelCreate ( void* mem, void* pl ) {
	if ( !mem ) return;
	struct EntityModel* obj = mem;
	struct EntityModel* objpl = pl;
	if ( pl ) {
		obj->type = objpl->type;
		obj->idx = objpl->idx;
		obj->window = objpl->window;
	} else {
		obj->type = 0;
		obj->idx = 0;
		obj->window = 0;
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

static ref_t spawnPanel ( window_t window, ref_t store, int x, int y, int idx ) {
	ref_t entity = spawnEntity ( store );
	renderobject_t robj = 0;
	shader_t vs, fs;
	vs = survReadShader ( window, model.vshader_path, SHADER_TYPE_VERTEX);
	fs = survReadShader ( window, model.fshader_path, SHADER_TYPE_FRAGMENT);
	shaderprogram_t program = survCreateProgramFrom( window, 2, vs, fs );
	
	survDestroyShader ( window, vs );
	survDestroyShader ( window, fs );

	survSpawnRenderObject(&robj, window);
	survRenderObjectSetData ( 
		window,
		robj,
		model.vertices,
		sizeof(Vertex),
		model.vertex_count,
		NULL,
		0,
		model.attribs,
		model.attrib_count,
		model.mode,
		SURV_USAGE_STATIC_DRAW
	);
	const struct EntityModel model = {
		.type = PANEL_MODEL,
		.window = window,
		.idx = idx,
	};
	state.object = robj;
	state.program = program;
	const struct Vector pos = {x, y};

	entityAddComponent ( entity, entity_model_comp, &model );
	entityAddComponent ( entity, position_comp, &pos );
	return entity;
}

static void renderSystem ( ref_t entity, void** components, void* payload ) {
	State* state = payload;
	printf ( "renderSystem\n" );
	struct EntityModel* type = components[0];
	struct Vector* position = components[1];

	model.panels[type->idx].x = position->x;
	model.panels[type->idx].y = position->y;
	model.panels[type->idx].z = type->idx / 3;
}

static void onInit ( Payload* pl ) {
	State* st = pl->ptr;
	model.panels = calloc ( WIDTH * HEIGHT, sizeof ( union PanelData ));
		
	st->campos = (vec3s){{ 0.0f, 0.0f, 8.0f }};
	entity_model_comp = componentRegister ( &entityModelMeta );
	position_comp = componentRegister ( &vectorMeta );

	survSpawnSSBO ( &st->panel, pl->rootwin );
	
	survSSBOSetData ( pl->rootwin, st->panel, sizeof ( union PanelData ) * WIDTH * HEIGHT, model.panels, SURV_USAGE_STATIC_DRAW);

	st->entstore = storeInit ( (struct StoreConfiguration) {
		.component_count = 2,
		.components = (component_t[]) { entity_model_comp, position_comp },
		.entity_capacity = 512
	} );


	
	for (char i = 0; i < WIDTH * HEIGHT; i++) {
		spawnPanel ( pl->rootwin, st->entstore, (i) & 0b11, (i >> 2) & 0b11, i);
	}

	systemRegister ( (struct System) {
		.stageidx = STAGE_RENDER,
		.count = 2,
		.req = (component_t[]) { entity_model_comp, position_comp },
		.fn = renderSystem
	}, st );
}

static void onRender ( Payload* pl ) {
	State* st = pl->ptr;

	mat4s m = glms_mat4_identity ( );
	m = glms_translate ( m, (vec3s) { OFFSET_X, OFFSET_Y, 0.0f } );
	mat4s view = glms_lookat (
		st->campos,
		(vec3s){{ 0.0f, 0.0f, 0.0f }},
		(vec3s){{ 0.0f, 1.0f, 0.0f }}
	);
	mat4s proj = glms_perspective ( glm_rad ( 60.0f ), (float)DEFAULT_WIDTH / (float)DEFAULT_HEIGHT, 0.1f, 100.0f );
	

	survSpSetMat4 ( pl->rootwin, st->program, "u_Model", (const float*)m.raw );
	survSpSetMat4 ( pl->rootwin, st->program, "u_View", (const float*)view.raw );
	survSpSetMat4 ( pl->rootwin, st->program, "u_Projection", (const float*)proj.raw );

	systemsUpdate ( STAGE_RENDER, st->entstore.store );
	survSSBOSetSubData ( pl->rootwin, st->panel, 0, sizeof ( union PanelData ) * WIDTH * HEIGHT, model.panels);
	survSSBOBind ( pl->rootwin, st->panel, 0 );

	survRenderObjectDrawInstanced ( pl->rootwin, st->object, st->program, WIDTH * HEIGHT );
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