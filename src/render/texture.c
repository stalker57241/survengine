#include <stddef.h>
#include <stdbool.h>

#include "render.h"
#include "texture.h"

#include "glad/gl.h"

#include "stb/image.h"

#include "surv/common.h"

#include "surv/render/texture.h"

static GLuint tex_ids[TEXTURE_MAX * WINDOW_MAX] = { 0 };
static unsigned int widths[TEXTURE_MAX * WINDOW_MAX] = { 0 };
static unsigned int heights[TEXTURE_MAX * WINDOW_MAX] = { 0 };

static texture_t tex_last[WINDOW_MAX] = {
	TEXTURE_MAX * 0,
	TEXTURE_MAX * 1,
	TEXTURE_MAX * 2,
	TEXTURE_MAX * 3,
	TEXTURE_MAX * 4,
	TEXTURE_MAX * 5,
	TEXTURE_MAX * 6,
	TEXTURE_MAX * 7,
	TEXTURE_MAX * 8,
	TEXTURE_MAX * 9,
	TEXTURE_MAX * 10,
	TEXTURE_MAX * 11,
	TEXTURE_MAX * 12,
	TEXTURE_MAX * 13,
	TEXTURE_MAX * 14,
	TEXTURE_MAX * 15,
};
static unsigned int gapcount[WINDOW_MAX] = { 0 };

static GLint getFilter ( enum TextureFilter filter ) {
	switch (filter)
	{
	default:
	case SURV_FILTER_LINEAR:	return GL_LINEAR;
	case SURV_FILTER_NEAREST:	return GL_NEAREST;
	}
}

static GLint getWrap ( enum TextureWrap wrap ) {
	switch (wrap)
	{
	default:
	case SURV_WRAP_REPEAT: 		return GL_REPEAT;
	case SURV_WRAP_CLAMP_TO_EDGE:	return GL_CLAMP_TO_EDGE;
	}
} 

int  survSpawnTextureFromFile ( texture_t* texture, window_t window, const char* path, enum TextureFilter filter, enum TextureWrap wrap ) {
	if ( !texture || !path || window >= WINDOW_MAX ) return FAIL;
	
	GladGLContext* gl = NULL;
	if ( windowGetContext ( &gl, window ) == FAIL ) return FAIL;
	
	unsigned int start = TEXTURE_MAX * window;
	unsigned int idx = 0;
	int found_gap = 0;
	
	if ( gapcount[window] > 0 ) {
		for ( unsigned int i = 0; i < tex_last[window] - start; i++ ) {
			if ( tex_ids[start + i] == 0 ) {
				idx = start + i;
				found_gap = 1;
				break;
			}
		}
	}
	if ( !found_gap ) {
		if ( tex_last[window] >= TEXTURE_MAX * ( window + 1 ) ) return FAIL;
		idx = tex_last[window];
	}

	int w = 0, h = 0, channels = 0;
	stbi_set_flip_vertically_on_load ( 1 );
	unsigned char* pixels = stbi_load ( path, &w, &h, &channels, 0 );
	if ( !pixels ) return FAIL;
	GLenum format = GL_RGB;
	GLenum internal_format = GL_RGB8;
	if (channels == 4) {
		format = GL_RGBA;
		internal_format = GL_RGBA8;
	} else if (channels == 1) {
		format = GL_RED;
		internal_format = GL_R8;
	} else if (channels != 3) {
		stbi_image_free ( pixels );
		return FAIL;
	}
	gl->GenTextures ( 1, &tex_ids[idx] );
	if ( tex_ids[idx] == 0 ) {
		stbi_image_free ( pixels );
		return FAIL;
	}
	gl->BindTexture ( GL_TEXTURE_2D, tex_ids[idx] );
	
	GLint min_filter = ( filter == SURV_FILTER_LINEAR ) ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST_MIPMAP_NEAREST;
	GLint mag_filter = getFilter ( filter );
	
	GLint gl_wrap = getWrap ( wrap );

	gl->TexParameteri ( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, min_filter );
	gl->TexParameteri ( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, mag_filter );

	gl->TexParameteri ( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, gl_wrap );
	gl->TexParameteri ( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, gl_wrap );

	gl->PixelStorei ( GL_UNPACK_ALIGNMENT, 1 );
	gl->TexImage2D ( GL_TEXTURE_2D, 0, internal_format, w, h, 0, format, GL_UNSIGNED_BYTE, pixels );
	gl->GenerateMipmap ( GL_TEXTURE_2D );

	gl->BindTexture ( GL_TEXTURE_2D, 0 );
	stbi_image_free ( pixels );

	widths[idx]  = (unsigned int) w;
	heights[idx] = (unsigned int) h;
	if ( !found_gap ) tex_last[window]++;
	else gapcount[window]--;

	*texture = idx + 1;
	return OK;
}
void survDropTexture ( window_t window, texture_t texture ) {
	if ( window >= WINDOW_MAX || texture <= TEXTURE_MAX * window || texture > TEXTURE_MAX * ( window + 1 ) ) return;

	GladGLContext* gl = NULL;
	if ( windowGetContext ( &gl, window ) == FAIL ) return;
	if ( tex_ids[texture - 1] == 0 ) return;
	gl->DeleteTextures ( 1, &tex_ids[texture - 1] );
	tex_ids[texture - 1] = 0;
	widths[texture - 1] = 0;
	heights[texture - 1] = 0;
	
	gapcount[window] ++;
}
int  survTextureBind ( window_t window, texture_t texture, unsigned int slot ) {
	if ( window >= WINDOW_MAX ||
		texture <= TEXTURE_MAX * window ||
		texture > TEXTURE_MAX * ( window + 1 ) ||
		slot >= 32
	) return FAIL;

	GLuint id = tex_ids[texture - 1];
	if ( id == 0 ) return FAIL;

	GladGLContext* gl = NULL;
	if ( windowGetContext ( &gl, window ) == FAIL ) return FAIL;

	gl->ActiveTexture ( GL_TEXTURE0 + slot );
	gl->BindTexture ( GL_TEXTURE_2D, id );
	return OK;
}

unsigned int survTextureGetWidth ( texture_t texture ) {
	if (texture == 0 || texture > TEXTURE_MAX * WINDOW_MAX ) return 0;
	return widths[texture - 1];
}
unsigned int survTextureGetHeight ( texture_t texture ) {
	if (texture == 0 || texture > TEXTURE_MAX * WINDOW_MAX ) return 0;
	return heights[texture - 1];
}

/* ENGINE */

GLuint getTextureId ( texture_t texture ) {
	if (texture == 0 || texture > TEXTURE_MAX * WINDOW_MAX ) return 0;
	return tex_ids[texture - 1];
}