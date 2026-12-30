#include <SDL3/SDL_init.h>
#include <stdio.h>
#include <string.h>


#include "stb/image.h"
#include <SDL3/SDL.h>

#include "surv/core.h"
#include "surv/common.h"
#include "surv/render/material.h"
#include "surv/render/window.h"

#include "render/render.h"
#include "render/material.h"
#include "render/window.h"
#include "input.h"
#include "default_shaders.h"

#define MAX_DELTA_TIME 0.1

#ifdef ENGINE_FRAMEWORK
#define SURV_STATIC static
#else
#define SURV_STATIC
#endif
static const char* appname = "surv-app";
static unsigned int appversion = SURV_MAKE_VERSION(0, 0, 1);

void survSetApplicationName(const char* name) {
    appname = name;
}
const char* survGetApplicationName(void) {
    return appname;
}
void survSetApplicationVersion(unsigned int major, unsigned int minor, unsigned int patch) {
    appversion = SURV_MAKE_VERSION(major, minor, patch);
}
unsigned int survGetApplicationVersion( void ) {
    return appversion;
}
int survLog(const char* fmt, ...) {
    va_list args;
    va_list argscopy;
    va_start(args, fmt);
    va_copy(argscopy, args);
    long length = vsnprintf(NULL, 0, fmt, argscopy);
    if (length == 0) {
        return 0;
    }
    va_end(argscopy);
    char* buffer = calloc(length + 1, sizeof(char));
    if (buffer == NULL) {
        return -1;
    }
    vsnprintf(buffer, length + 1, fmt, args);
    va_end(args);
    SDL_Log(buffer);
    free(buffer);
    return length;
}

/*!
    \retval NULL, when no base path available
    \retval Base path to runtime, when no `path` provided
    \retval 'Base/`path`; when `path` provided
*/
char* survPathAbsolute(const char* path) {
    const char* base = SDL_GetBasePath();
    if (path == NULL) return base;
    if (base == NULL) return NULL;
    char* newpath = NULL;
    if (SDL_asprintf(&newpath, "%s%s", base, path) < 0) return NULL;
    return newpath;
}
SURV_STATIC int survInitWindower() {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf( stderr, "Failed to init SDL\n");
        return FAIL;
    }
    return OK;
}
SURV_STATIC int survRenderInit() {
    if (initVulkan ( ) == FAIL) {
        fprintf( stderr, "Failed to init Vulkan\n");
        return FAIL;
    }
    return OK;
}
SURV_STATIC void survDestroyWindower() {
    SDL_Quit();
}
SURV_STATIC void survRenderDestroy() {
    destroyVulkan ( );
}
#ifdef ENGINE_FRAMEWORK
static struct {
    int status;
    int playing;
    char title[64];
    Payload payload;
    sceneTerminate sterm;
    sceneRender srender;
    sceneUpdate supdate;
    const Scene* nextScene;
} state = {
    0, 1, "Surv engine", { .ptr = NULL },
    NULL, NULL, NULL, NULL,
};

extern int preinit ( void );
extern void postterminate ( void );

void survLoadScene ( const Scene* scene ) {
    state.nextScene = scene;
}
void survSetExitCode ( int code ) {
    state.status = code;
}
void survStopPlay ( void ) {
    state.playing = 0;
}

void survSetTitle ( const char _title[64] ) {
    memcpy(state.title, _title, MIN(strlen(_title), 64));
}
static void pollEvents ( void ) {
    SDL_Event event;
    union InputEvents e;
    handler h;
    while ( SDL_PollEvent ( &event ) ) {
        switch (event.type)
        {
        case SDL_EVENT_MOUSE_MOTION:
            e.mm.xrel = event.motion.xrel;
            e.mm.yrel = event.motion.yrel;
            h = getEventHandler(INPUT_EVENT_MOUSE_MOTION);
            if (h != NULL) h ((InputEvent) {.type = INPUT_EVENT_MOUSE_MOTION, .event = e});
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
            e.mb.action = event.type - SDL_EVENT_MOUSE_BUTTON_DOWN + SURV_ACTION_PRESS;
            e.mb.button = event.button.button;
            e.mb.x = event.button.x;
            e.mb.y = event.button.y;
            h = getEventHandler(INPUT_EVENT_MOUSE_BUTTON);
            if (h != NULL) h ((InputEvent) {.type = INPUT_EVENT_MOUSE_BUTTON, .event = e});
            break;
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP:
            e.k.action = event.type - SDL_EVENT_KEY_DOWN + SURV_ACTION_PRESS;
            if (event.key.key > 0xFF) break;
            e.k.key = event.key.key;
            e.k.mod = event.key.mod;
            e.k.scancode = event.key.scancode;
            h = getEventHandler(INPUT_EVENT_KEY);
            if (h != NULL) h ((InputEvent) {.type = INPUT_EVENT_KEY, .event = e});
            break;
        case SDL_EVENT_QUIT:
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            survStopPlay();
            break;
        
        default:
            break;
        }
    }
}
static void applyScene ( void ) {
    state.payload.ptr = state.nextScene->payload;
    state.srender = state.nextScene->render;
    state.supdate = state.nextScene->update;
    state.sterm = state.nextScene->terminate;

    if ( state.nextScene->init ) state.nextScene->init ( &state.payload );
}

int main ( int argc, const char* argv[] ) {
    survInitWindower();
    survRenderInit();
    state.status = preinit ( );
    stbi_set_flip_vertically_on_load(true);
    if ( survRSpawnWindow ( &state.payload.rootwin, state.title, DEFAULT_WIDTH, DEFAULT_HEIGHT, 0, 0 ) != OK ) {
		printf("Failed to create window\n");
        return FAIL;
	}
    if (state.status != 0) {
        state.playing = 0;
    }

	survRSetupMaterialShader(state.payload.rootwin, state.payload.rootwin->default_material, 2,
		(Shader) { SURV_SHADER_STAGE_VERTEX_BIT, "main", (File) {default_vertex, default_vertex_size}},
		(Shader) { SURV_SHADER_STAGE_FRAGMENT_BIT, "main", (File) {default_fragment, default_fragment_size}}
	);

    u64 last_time = SDL_GetPerformanceCounter ( );
    const double perf_freq = (double)SDL_GetPerformanceFrequency ( );

    while ( state.playing == 1 ) {
        u64 current_time = SDL_GetPerformanceCounter ( );
        double delta = (double)( current_time - last_time ) / perf_freq;
        last_time = current_time;

        if (delta > MAX_DELTA_TIME) delta = MAX_DELTA_TIME;
        state.payload.delta = delta;

        if ( state.nextScene ) {
            vkDeviceWaitIdle(getRenderEngine()->device);
            if ( state.sterm ) state.sterm ( &state.payload );
            applyScene ( );
            state.nextScene = NULL;
        }
        
        if ( state.supdate ) state.supdate ( &state.payload );
        
        // survWindowClear( state.payload.rootwin );
	    survRSetCurrentMaterial(state.payload.rootwin, state.payload.rootwin->default_material);
        if ( state.srender ) state.srender ( &state.payload );
        
        pollEvents ( );
    }
    
    vkDeviceWaitIdle(getRenderEngine()->device);
    if ( state.sterm ) state.sterm ( &state.payload );
    survRDestroyMaterial(state.payload.rootwin->default_material);
    state.payload.rootwin->default_material = NULL;
    postterminate ( );
    survRDestroyWindow( state.payload.rootwin );
    survRenderDestroy();
    survDestroyWindower();
    return state.status;
}
#endif /* ENGINE_FRAMEWORK */

