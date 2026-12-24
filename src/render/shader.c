#include "surv/render/window.h"
#include "surv/render/shader.h"

#include "window.h"


int setShaderVertex(Window* window, const char* spir_v_shader) {
    window->vertex_shader = spir_v_shader;
}
int setShaderFragment(Window* window, const char* spir_v_shader) {
    window->fragment_shader = spir_v_shader;
}