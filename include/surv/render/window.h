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

int srvWindowSpawn ( window_t* window, const char* );
int srvWindowSpawnV ( window_t* window, const char*, Vector2 size );
int srvWindowSpawnR ( window_t* window, const char*, Rect2 );

int srvDestroyWindow ( window_t window );

int srvWindowShouldClose ( window_t window );
int srvWindowSwapBuffers ( window_t window );

int srvWindowSetKeyHandler ( window_t window, keyhandlerfn fn );
int srvWindowSetMouseButtonHandler ( window_t window, mousebuttonhandlerfn fn );
int srvWindowSetMouseMotionHandler ( window_t window, mousemotionhandlerfn fn );

int srvWindowClear ( window_t window );

/* TESTING */

int srvWindowTest ( window_t window );

#endif /* SURV_RENDER_WINDOW_H */
