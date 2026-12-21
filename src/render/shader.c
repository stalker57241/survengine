#include "surv/render/shader.h"
#include <GLFW/glfw3.h>
#include <stdio.h>
#include <stdlib.h>
#include "glad/gl.h"
#include "render.h"
#include "surv/common.h"
#include "surv/render/common.h"
#include "surv/render/window.h"


static shader_t shaders[SHADER_MAX * WINDOW_MAX] = { 0 };
static shader_t shader_last[WINDOW_MAX] = {
    SHADER_MAX * 0,
    SHADER_MAX * 1,
    SHADER_MAX * 2,
    SHADER_MAX * 3,
    SHADER_MAX * 4,
    SHADER_MAX * 5,
    SHADER_MAX * 6,
    SHADER_MAX * 7,
    SHADER_MAX * 8,
    SHADER_MAX * 9,
    SHADER_MAX * 10,
    SHADER_MAX * 11,
    SHADER_MAX * 12,
    SHADER_MAX * 13,
    SHADER_MAX * 14,
    SHADER_MAX * 15,
};
static shader_t gapcount[WINDOW_MAX] = { 0 };

static char* readfile ( const char* path, int* length ) {
    char* buffer = NULL;
    if ( !length ) goto no_file;
    FILE* f = fopen ( path, "rb" );
    
    if (!f) goto no_file;
    
    fseek(f, 0, SEEK_END);
    *length = ftell(f);
    fseek(f, 0, SEEK_SET);
    
    buffer = calloc ( *length, sizeof(char) );
    
    if (!buffer) goto no_buffer;
    fread(buffer, *length, sizeof(char), f);
    
/* When */ no_buffer:
    fclose(f);

/* When */ no_file:
    return buffer;
}

/*!
    \brief read some shader code from `path`
    \param[in]    path    path to file
    \param[in]    type    type of shader
    \retval `0` when errors
    \retval shader idx when `OK`
*/

shader_t srvReadShader ( window_t window, const char* path, enum ShaderType type ) {
    if (window >= WINDOW_MAX ) return 0;
    int flen = 0;
    char* file = readfile( path, &flen );
    if (!file) return 0;
    GladGLContext* gl;
    windowGetContext ( &gl, window );
    int stype;
    switch ( type ) {
    case SHADER_TYPE_VERTEX:
        stype = GL_VERTEX_SHADER;
        break;
    case SHADER_TYPE_FRAGMENT:
        stype = GL_FRAGMENT_SHADER;
        break;
    default: 
        free ( file );
        return 0;
    }
    shader_t start = SHADER_MAX * window;
    shader_t idx = 0;
    int found_gap = 0;
    if ( gapcount [window] > 0 ) {
        for ( shader_t offi = 0; offi < shader_last[window] - start; offi++ ) {
            if ( shaders [start + offi] == 0 ) {
                idx = start + offi;
                found_gap = 1;
                break;
            }
        }
    }
    
    if ( !found_gap ) {
        if ( shader_last [window] >= SHADER_MAX * ( window + 1 ) ) {
            free ( file );
            return 0;
        }
        idx = shader_last [window];
    }
    
    shaders [idx] = gl->CreateShader ( stype );
    if ( shaders [idx] == 0) return 0;

    gl->ShaderSource ( shaders[idx], 1, (const GLchar* const*) &file, &flen );
    gl->CompileShader ( shaders[idx] );
    free(file);
    int status = GL_FALSE;
    gl->GetShaderiv( shaders[idx], GL_COMPILE_STATUS, &status );
    if (status == GL_TRUE) {
        if ( !found_gap ) shader_last[window]++;
        else gapcount [window] --;
        return idx + 1;
    }
#ifdef SHADER_DEBUG
    gl->GetShaderiv( shaders[idx], GL_INFO_LOG_LENGTH, &status );
    if (status > 0) {
        char* buffer = calloc ( status, sizeof (char) );
        if ( buffer ) {
            gl->GetShaderInfoLog ( shaders[idx], status, &status, buffer );
            fprintf ( stderr, "%*s\n", status, buffer);
            free(buffer);
        }
    }
#endif
    gl->DeleteShader(shaders[idx]);
    shaders[idx] = 0;
    return 0;
}

void srvDestroyShader ( window_t window, shader_t shader ) {
    if ( window >= WINDOW_MAX || shader <= SHADER_MAX * window || shader > SHADER_MAX * ( window + 1 ) ) return;
    
    GladGLContext* gl;
    if ( windowGetContext ( &gl, window ) == FAIL) return;
    if ( shaders[shader - 1] == 0 ) return;

    gl->DeleteShader(shaders[shader - 1]);
    shaders[shader - 1] = 0;
    gapcount [window] ++;
}

/* ENGINE */

unsigned int getShaderId ( shader_t shader ) {
    if (shader == 0 || shader > SHADER_MAX * WINDOW_MAX) return 0;
    return shaders[shader - 1];
}
