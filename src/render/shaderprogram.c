#include <stdarg.h>
#include <stdio.h>

#include "render.h"
#include "shader.h"
#include "shaderprogram.h"

#include "surv/common.h"
#include "surv/render/shader.h"
#include "surv/render/shaderprogram.h"

#include "glad/gl.h"


static shaderprogram_t programs[SHADERPROGRAM_MAX * WINDOW_MAX] = { 0 };
static shaderprogram_t program_last[WINDOW_MAX] = {
	SHADERPROGRAM_MAX * 0,
	SHADERPROGRAM_MAX * 1,
	SHADERPROGRAM_MAX * 2,
	SHADERPROGRAM_MAX * 3,
	SHADERPROGRAM_MAX * 4,
	SHADERPROGRAM_MAX * 5,
	SHADERPROGRAM_MAX * 6,
	SHADERPROGRAM_MAX * 7,
	SHADERPROGRAM_MAX * 8,
	SHADERPROGRAM_MAX * 9,
	SHADERPROGRAM_MAX * 10,
	SHADERPROGRAM_MAX * 11,
	SHADERPROGRAM_MAX * 12,
	SHADERPROGRAM_MAX * 13,
	SHADERPROGRAM_MAX * 14,
	SHADERPROGRAM_MAX * 15,
};
static shaderprogram_t gapcount[WINDOW_MAX] = { 0 };
static shaderprogram_t activeprograms[WINDOW_MAX] = { 0 };

shaderprogram_t survCreateProgramFrom ( window_t window, unsigned int shadercount, ... ) {
	if ( window >= WINDOW_MAX || shadercount == 0 ) return 0;
	
	GladGLContext* gl = NULL;
	if ( windowGetContext ( &gl, window ) == FAIL ) return 0;

	shaderprogram_t idx = 0;
	int found_gap = 0;
	if ( gapcount [window] > 0 ) {
		shaderprogram_t start = SHADERPROGRAM_MAX * window;
		for ( shaderprogram_t offi = 0; offi < program_last[window] - start; offi++ ) {
			if ( programs[start + offi] == 0 ) {
				idx = start + offi;
				found_gap = 1;
				break;
			}
		}
	}

	if ( !found_gap ) {
		if ( program_last[window] >= SHADERPROGRAM_MAX * ( window + 1 ) ) return 0;
		idx = program_last[window];
	}

	programs[idx] = gl->CreateProgram ( );
	if ( programs [idx] == 0) return 0;

	va_list args, detach;
	va_start ( args, shadercount );
	va_copy( detach, args );
	
	int valid = 1;
	for ( unsigned int i = 0; i < shadercount; i++ ) {
		shader_t shid = va_arg ( args, shader_t );
		if ( shid <= SHADER_MAX * window || shid > SHADER_MAX * ( window + 1 ) ) {
			valid = 0;
			break;
		}
		GLuint shader = getShaderId ( shid );
		if ( shader == 0 ) {
			valid = 0;
			break;
		}
		gl->AttachShader ( programs[idx], shader );
	}
	va_end ( args );

	if ( !valid ) {
		va_end ( detach );
		gl->DeleteProgram ( programs[idx] );
		programs[idx] = 0;
		return 0;
	}

	gl->LinkProgram( programs [idx] );

	for ( unsigned int i = 0; i < shadercount; i++ ) {
		shader_t shid = va_arg ( detach, shader_t );
		GLuint shader = getShaderId ( shid );
		if ( shader != 0 ) {
			gl->DetachShader ( programs[idx], shader );
		}
	}

	va_end ( detach );
	int status = GL_FALSE;
	gl->GetProgramiv ( programs[idx], GL_LINK_STATUS, &status);
	if ( status == GL_TRUE ) {
		if ( !found_gap ) program_last[window]++;
		else gapcount [window] --;
		return idx + 1;
	}
#ifdef PROGRAM_DEBUG
	gl->GetProgramiv( programs[idx], GL_INFO_LOG_LENGTH, &status );
	if (status > 0) {
		char* buffer = calloc ( status, sizeof (char) );
		if ( buffer ) {
			gl->GetProgramInfoLog ( programs[idx], status, &status, buffer );
			fprintf ( stderr, "%.*s\n", status, buffer);
			free ( buffer );
		}
	}
#endif
	gl->DeleteProgram(programs[idx]);
	programs[idx] = 0;
	return 0;
}
void survDestroyProgram ( window_t window, shaderprogram_t program ) {
	if ( window >= WINDOW_MAX || program <= SHADERPROGRAM_MAX * window || program > SHADERPROGRAM_MAX * ( window + 1 ) ) return;

	GladGLContext* gl = NULL;
	if (windowGetContext ( &gl, window ) != OK) return;
	if (programs [program - 1] == 0 ) return;

	gl->DeleteProgram ( programs [ program - 1] );
	if (activeprograms [window] == program ) {
		activeprograms [window] = 0;
	}
	programs [program - 1] = 0;
	gapcount [window] ++;
}


static GLint getUniformLoc ( GladGLContext* gl, window_t window, shaderprogram_t program, const char* name ) {
    if ( !name || program <= SHADERPROGRAM_MAX * window || program > SHADERPROGRAM_MAX * ( window + 1 ) ) {
        return -1;
    }
    unsigned int id = getProgramId ( program );
    if ( id == 0 ) return -1;

    spUseProgram ( window, program );
    return gl->GetUniformLocation ( id, name );
}
static void setUniform ( window_t window, shaderprogram_t program, const char* name, enum UniformType type, const void* data ) {
    if ( !name || !data || program <= SHADERPROGRAM_MAX * window || program > SHADERPROGRAM_MAX * ( window + 1 ) ) {
        return;
    }

    unsigned int id = getProgramId ( program );
    if ( id == 0 ) return;

    GladGLContext* gl = NULL;
    if ( windowGetContext ( &gl, window ) == FAIL ) return;

    spUseProgram ( window, program );
    GLint loc = gl->GetUniformLocation ( id, name );
    if ( loc == -1 ) return;

    switch ( type ) {
    case UNI_INT:   gl->Uniform1i ( loc, *(const int*)data ); break;
    case UNI_FLOAT: gl->Uniform1f ( loc, *(const float*)data ); break;
    case UNI_VEC2:  gl->Uniform2fv ( loc, 1, (const float*)data ); break;
    case UNI_VEC3:  gl->Uniform3fv ( loc, 1, (const float*)data ); break;
    case UNI_VEC4:  gl->Uniform4fv ( loc, 1, (const float*)data ); break;
    case UNI_MAT3:  gl->UniformMatrix3fv ( loc, 1, GL_FALSE, (const float*)data ); break;
    case UNI_MAT4:  gl->UniformMatrix4fv ( loc, 1, GL_FALSE, (const float*)data ); break;
    }
}

void survSpSetInt   ( window_t window, shaderprogram_t program, const char* name, int value )           { setUniform ( window, program, name, UNI_INT, &value);     };
void survSpSetFloat ( window_t window, shaderprogram_t program, const char* name, float value )         { setUniform ( window, program, name, UNI_FLOAT, &value);   };
void survSpSetVec2  ( window_t window, shaderprogram_t program, const char* name, const float* value )  { setUniform ( window, program, name, UNI_VEC2, value);    };
void survSpSetVec3  ( window_t window, shaderprogram_t program, const char* name, const float* value )  { setUniform ( window, program, name, UNI_VEC3, value);    };
void survSpSetVec4  ( window_t window, shaderprogram_t program, const char* name, const float* value )  { setUniform ( window, program, name, UNI_VEC4, value);    };
void survSpSetMat3  ( window_t window, shaderprogram_t program, const char* name, const float* value )  { setUniform ( window, program, name, UNI_MAT3, value);    };
void survSpSetMat4  ( window_t window, shaderprogram_t program, const char* name, const float* value )  { setUniform ( window, program, name, UNI_MAT4, value);    };


/* ENGINE */

unsigned int getProgramId ( shaderprogram_t program ) {
	if ( program == 0 || program > SHADERPROGRAM_MAX * WINDOW_MAX) return 0;
	return programs [program - 1];
}

void spUseProgram ( window_t window, shaderprogram_t program ) {
	if (	window >= WINDOW_MAX ||
		program <= SHADERPROGRAM_MAX * window ||
		program > SHADERPROGRAM_MAX * ( window + 1 )
	) return;
	unsigned int id = getProgramId ( program );
	if (id == 0) return;

	GladGLContext* gl = NULL;
	if (windowGetContext ( &gl, window ) != OK) return;
	
	if (activeprograms[window] != program) {
		gl->UseProgram ( id );
		activeprograms[window] = program;
	}
}