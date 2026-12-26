#ifndef SURV_RENDER_WINDOW_H
#define SURV_RENDER_WINDOW_H

#include <SDL3/SDL.h>
#include <vulkan/vulkan.h>

#include "surv/render/vma.h"

#ifndef CMD_BUFFERS
#   define CMD_BUFFERS 2
#endif

#define WINDOW_MAX ((size_t) 16)
#define WINDOW_NULL ((WINDOW_MAX) + (1))

#define DEFAULT_WIDTH 800
#define DEFAULT_HEIGHT 450
#define DEFAULT_SIZE ((Vector2) {DEFAULT_WIDTH, DEFAULT_HEIGHT})
#define DEFAULT_RECT ((Rect2) { {0, 0}, DEFAULT_SIZE})

typedef struct Window Window;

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

int survRSpawnWindow(Window** pwindow, const char* name, unsigned int width, unsigned int height, unsigned int x, unsigned int y);
int survRDestroyWindow(Window* window);

int survRWindowResetCurrentMaterial(Window* window);

#ifdef __cplusplus
}
#endif

#endif /* SURV_RENDER_WINDOW_H */ 
