/* STD */
#include <stdbool.h>
#include <stdlib.h>

/* PUBLIC */
#include "surv/common.h"
#include "surv/render/window.h"

/* INTERNAL */
#include "window.h"
#include "render.h"

static int window_count = 0;

/*!
    \brief Spawns window
    \param[out] pwindow Pointer to pointer for Window
    \param[in] name     Window's name
    \param[in] width    Window's width
    \param[in] height   Window's height
    \param[in] x        Window's position at x axis
    \param[in] y        Window's position at y axis
    \retval 0 (`OK`) when success
    \retval -1 (`FAIL`) when failed
*/
int survRSpawnWindow(Window** pwindow, const char* name, unsigned int width, unsigned int height, unsigned int x, unsigned int y) {
    if (pwindow == NULL) {
        printf("No pwindow catches it\n");
        return FAIL;
    }
    Window* window = calloc(1, sizeof(struct Window));
    if (window == NULL) {
        printf("Failed to alloc window\n");
        return FAIL;
    }

    window->source_win = SDL_CreateWindow(
        name,
        width,
        height,
        (SDL_WINDOW_VULKAN)
    );
    if (window->source_win == NULL) {
        printf("Failed to create real window\n");
        free(window);
        return FAIL;
    }
    SDL_SetWindowPosition(window->source_win, x, y);

    if (attachVulkan(window) != OK) {
        printf("Failed to attach vulkan\n");
        SDL_DestroyWindow(window->source_win);
        free(window);
        return FAIL;
    }
    *pwindow = window;
    window_count ++;
    return OK;
}

/*!
    \brief Destroys window
    \param[out] pwindow Pointer to pointer for Window
    \retval 0 (`OK`) when successful
    \retval -1 (`FAIL`) when no window provided
*/
int survRDestroyWindow(Window* window) {
    if (window == NULL) return FAIL;

    detachVulkan(window);
    SDL_DestroyWindow(window->source_win);
    free(window);
    return OK;
}
int survRWindowResetCurrentMaterial(Window* window) {
    survRSetCurrentMaterial(window, NULL);
}
/* INTERNAL */

int getWindowCount ( void ) {
    return window_count;
}