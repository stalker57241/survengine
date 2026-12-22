#include "surv/render/common.h"
#include "render.h"

#include "surv/common.h"
#include "surv/render/input.h"
#include "surv/render/window.h"

#include "glad/gl.h"

#include <GLFW/glfw3.h>

#include <stdbool.h>
#include <string.h>
#include <stdlib.h>

#define WINDOW_PAYLOAD_MAX 128

static struct Window {
    GLFWwindow* window;
    GladGLContext context;
    void* handlers[INPUT_EVENT_TYPE_MAX];
} windows[WINDOW_MAX] = { 0 };

/* WINDOW PAYLOAD */
/*
    RENDER_OBJECT_COUNT = (ushort) 0
*/


static window_t last_window = 0;

static GLFWwindow* spawnWindow ( const char* name, unsigned int width, unsigned int height, unsigned int x, unsigned int y ) {

    glfwWindowHint(GLFW_POSITION_X, x);
    glfwWindowHint(GLFW_POSITION_Y, y);

    GLFWwindow* window = glfwCreateWindow(width, height, name, NULL, NULL);
    if ( window == NULL ) return NULL;

    glfwSetKeyCallback( window, renderKeyCallback );
    glfwSetMouseButtonCallback( window, renderMouseButtonCallback );
    glfwSetCursorPosCallback ( window, renderCursorPosCallback );
    return window;
}
static int preinitWindow ( GLFWwindow* realwindow, struct Window* window ) {
    window->window = realwindow;
    glfwMakeContextCurrent( realwindow );
    gladLoaderLoadGLContext ( &window->context );
    memset ( windows[last_window].handlers, 0, sizeof( void* [INPUT_EVENT_TYPE_MAX] ) );

    renderFirstMouse ( (window_t) ( window - windows ) );
    window->context.Enable ( GL_DEPTH_TEST );
    window->context.Enable ( GL_CULL_FACE );

    window->context.DepthFunc ( GL_LESS );
    window->context.CullFace ( GL_BACK );
    window->context.FrontFace ( GL_CCW );

    return OK;
}
int survWindowSpawn ( window_t* window, const char* name ) {
    if ( !window || last_window >= WINDOW_MAX ) return FAIL;
    GLFWwindow* win = spawnWindow ( name, DEFAULT_WIDTH, DEFAULT_HEIGHT, 0, 0 );
    if ( !win ) return FAIL;
    if (last_window == 0) {
        glfwMakeContextCurrent ( win );
    }
    preinitWindow(win, windows + last_window);

    *window = last_window++;
    return OK;
}
int survWindowSpawnV ( window_t* window, const char* name, Vector2 size ) {
    if ( !window || last_window >= WINDOW_MAX ) return FAIL;
    GLFWwindow* win = spawnWindow(name, size.x, size.y, 0, 0);
    if ( !win ) return FAIL;
    if (last_window == 0) {
        glfwMakeContextCurrent(win);
    }

    preinitWindow(win, windows + last_window);
    
    *window = last_window++;
    return OK;
}

int survWindowSpawnR ( window_t* window, const char* name, Rect2 rect ) {
    if ( !window || last_window >= WINDOW_MAX ) return FAIL;
    GLFWwindow* win = spawnWindow(name, rect.size.x, rect.size.y, rect.start.x, rect.start.y);
    if ( !win ) return FAIL;
    if (last_window == 0) {
        glfwMakeContextCurrent(win);
    }

    preinitWindow(win, windows + last_window);

    *window = last_window++;
    return OK;
}

int survDestroyWindow ( window_t window ) {
    if ( window >= last_window ) return FAIL;

    windows[window].context.Disable ( GL_DEPTH_TEST );
    windows[window].context.Disable ( GL_CULL_FACE );
    glfwDestroyWindow(windows[window].window);
    windows[window].window = NULL;
    memset(windows[window].handlers, 0, sizeof(void*[INPUT_EVENT_TYPE_MAX]));

    gladLoaderUnloadGLContext( &(windows[window].context) );
    return OK;
}

/*!
    \retval `true` when should close
    \retval `false` when shouldn't
*/
int survWindowShouldClose ( window_t window ) {
    if (window > last_window) return false;

    return glfwWindowShouldClose( windows[window].window );
}
int survWindowSwapBuffers ( window_t window ) {
    if (window > last_window || windows[window].window == NULL) return FAIL;
    glfwSwapBuffers(windows[window].window);
    return OK;
}

int survWindowMakeCurrent ( window_t window ) {
    if (window > last_window || windows[window].window == NULL) return FAIL;
    glfwMakeContextCurrent( windows[window].window );

    return OK;
}

int survWindowSetKeyHandler ( window_t window, keyhandlerfn fn ) {
    if (window > last_window || windows[window].window == NULL) return FAIL;
    windows[window].handlers[INPUT_EVENT_KEY] = fn;
    return OK;
}

int survWindowSetMouseButtonHandler ( window_t window, mousebuttonhandlerfn fn ) {
    if (window > last_window || windows[window].window == NULL) return FAIL;
    windows[window].handlers[INPUT_EVENT_MOUSE_BUTTON] = fn;
    return OK;
}

int survWindowSetMouseMotionHandler ( window_t window, mousemotionhandlerfn fn ) {
    if (window > last_window || windows[window].window == NULL) return FAIL;
    windows[window].handlers[INPUT_EVENT_MOUSE_MOTION] = fn;
    return OK;
}

int survWindowClear ( window_t window ) {
    if (window > last_window || windows[window].window == NULL) return FAIL;
    windows[window].context.Clear ( GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT );
    return OK;
}

/* ENGINE */

int windowGetIndex ( window_t* index, GLFWwindow* window ) {
    if (!index || !window) return FAIL;
    int i = 0;
    while (i <= last_window && windows[i].window != window) {
        i++;
    }
    if (i > last_window) return FAIL;
    *index = i;
    return OK;
}

void* windowGethandler ( window_t window, enum InputEventType type ) {
    if (window > last_window || windows[window].window == NULL) return NULL;
    return windows[window].handlers[type];
}

int windowGetContext ( GladGLContext** pctx, window_t window ) {
    if (window > last_window || windows[window].window == NULL || pctx == NULL) return FAIL;

    *pctx = &windows[window].context;
    return OK;
}
