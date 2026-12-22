#ifndef SURV_RENDER_WINDOW_H
#define SURV_RENDER_WINDOW_H

#include "surv/render/input.h"

#define WINDOW_MAX ((window_t) 16)
#define WINDOW_NULL ((WINDOW_MAX) + (1))

#define DEFAULT_WIDTH 800
#define DEFAULT_HEIGHT 450
#define DEFAULT_SIZE ((Vector2) {DEFAULT_WIDTH, DEFAULT_HEIGHT})
#define DEFAULT_RECT ((Rect2) { {0, 0}, DEFAULT_SIZE})

typedef unsigned int window_t;

typedef struct {
    unsigned int x, y;
} Vector2;

typedef struct {
    Vector2 start;
    Vector2 size;
} Rect2;

#ifdef __cplusplus
extern "C" {
#endif

int survWindowSpawn ( window_t* window, const char* );
int survWindowSpawnV ( window_t* window, const char*, Vector2 size );
int survWindowSpawnR ( window_t* window, const char*, Rect2 );

int survDestroyWindow ( window_t window );
int survDestroyWindow ( window_t window );

int survWindowShouldClose ( window_t window );
int survWindowSwapBuffers ( window_t window );
int survWindowShouldClose ( window_t window );
int survWindowSwapBuffers ( window_t window );

int survWindowSetKeyHandler ( window_t window, keyhandlerfn fn );
int survWindowSetMouseButtonHandler ( window_t window, mousebuttonhandlerfn fn );
int survWindowSetMouseMotionHandler ( window_t window, mousemotionhandlerfn fn );
int survWindowSetKeyHandler ( window_t window, keyhandlerfn fn );
int survWindowSetMouseButtonHandler ( window_t window, mousebuttonhandlerfn fn );
int survWindowSetMouseMotionHandler ( window_t window, mousemotionhandlerfn fn );

int survWindowClear ( window_t window );

#ifdef __cplusplus
}
#endif

#endif /* SURV_RENDER_WINDOW_H */
