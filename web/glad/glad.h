// En la web, glad se cambia por las cabeceras de OpenGL ES 3 (WebGL 2) y lo poco que no existe ahí se queda en nada.
#pragma once
#include <GLES3/gl3.h>
typedef void* (*GLADloadproc)(const char*);
inline int gladLoadGLLoader(GLADloadproc) { return 1; }
#define GL_MULTISAMPLE GL_DITHER            // el suavizado siempre está activo; DITHER ya lo está de fábrica
inline void glDrawBuffer(GLenum b) { glDrawBuffers(1, &b); }
