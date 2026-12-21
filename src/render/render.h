#ifndef RENDER_H
#define RENDER_H
#   ifdef ENGINE
#       ifndef GLFW_INCLUDE_NONE
#          define GLFW_INCLUDE_NONE
#       endif

#       include "surv/render/common.h"
#       include "surv/render/input.h"
#       include "surv/render/window.h"
#       include <GLFW/glfw3.h>

int renderInit ( void );
void renderTerminate ( void );

void renderPollEvents ( void );

void renderFirstMouse ( window_t window );

void renderKeyCallback ( GLFWwindow* window, int key, int scancode, int action, int mods );
void renderMouseButtonCallback ( GLFWwindow* window, int button, int action, int mods );
void renderCursorPosCallback ( GLFWwindow* window, double xpos, double ypos );

int windowGetIndex ( window_t*, GLFWwindow* );

void* windowGethandler ( window_t, enum InputEventType type );

#       ifdef RENDER
#           include "glad/gl.h"
int windowGetContext ( GladGLContext** pctx, window_t window );
#       endif

#   endif
#endif /* RENDER_H */