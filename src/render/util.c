#include "glad/gl.h"
#include "surv/render/renderobject.h"

unsigned int getUsage ( enum Usage usage ) {
    switch ( usage ) {
    default:
    case SURV_USAGE_STATIC_DRAW:    return GL_STATIC_DRAW;
    case SURV_USAGE_DYNAMIC_DRAW:   return GL_DYNAMIC_DRAW;
    }
}

unsigned int getType ( enum Type type ) {
    switch (type)
    {
    default:
    case SURV_TYPE_FLOAT: return GL_FLOAT;
    
    }
}