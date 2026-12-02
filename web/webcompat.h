#pragma once
// Web (Emscripten) compatibility layer for Temple Dash 3D.
//
// Emscripten's GLUT/GLU emulation lacks the solid-shape helpers
// (glutSolidCube/Sphere/Cone/Torus), GLU quadrics, gluBuild2DMipmaps and the
// bitmap-font text functions, and its emulated fixed-function lighting
// ignores glColor (no GL_COLOR_MATERIAL). This header is force-included into
// every game source file by build_web.sh (-include web/webcompat.h) and
// redirects those calls to replacements in webcompat.cpp, which also do the
// per-vertex lighting on the CPU so colored, lit objects look like the
// desktop build. Native builds never include this file.

#if defined(__EMSCRIPTEN__) && !defined(WC_IMPL)

#include <GL/glut.h>
#include <GL/glu.h>

#ifdef __cplusplus
extern "C" {
#endif
void wc_glEnable(GLenum cap);
void wc_glDisable(GLenum cap);
void wc_glColor3f(GLfloat r, GLfloat g, GLfloat b);
void wc_glColor4f(GLfloat r, GLfloat g, GLfloat b, GLfloat a);
void wc_glLightfv(GLenum light, GLenum pname, const GLfloat* params);
void wc_glColorMaterial(GLenum face, GLenum mode);
void wc_glNormal3f(GLfloat x, GLfloat y, GLfloat z);
void wc_glShadeModel(GLenum mode);
void wc_gluPerspective(GLdouble fovy, GLdouble aspect, GLdouble zNear, GLdouble zFar);
void wc_gluLookAt(GLdouble ex, GLdouble ey, GLdouble ez, GLdouble cx, GLdouble cy, GLdouble cz,
                  GLdouble ux, GLdouble uy, GLdouble uz);
void wc_gluOrtho2D(GLdouble l, GLdouble r, GLdouble b, GLdouble t);
int  wc_gluBuild2DMipmaps(GLenum target, GLint internalFormat, GLsizei w, GLsizei h,
                          GLenum format, GLenum type, const void* data);

void wc_glRasterPos2f(GLfloat x, GLfloat y);
void wc_glutBitmapCharacter(void* font, int c);
int  wc_glutBitmapWidth(void* font, int c);

void wc_glutSolidCube(GLdouble size);
void wc_glutSolidSphere(GLdouble radius, GLint slices, GLint stacks);
void wc_glutSolidCone(GLdouble base, GLdouble height, GLint slices, GLint stacks);
void wc_glutSolidTorus(GLdouble inner, GLdouble outer, GLint sides, GLint rings);

typedef struct WcQuadric WcQuadric;
WcQuadric* wc_gluNewQuadric(void);
void wc_gluDeleteQuadric(WcQuadric* q);
void wc_gluCylinder(WcQuadric* q, GLdouble base, GLdouble top, GLdouble height, GLint slices, GLint stacks);
void wc_gluDisk(WcQuadric* q, GLdouble inner, GLdouble outer, GLint slices, GLint loops);
#ifdef __cplusplus
}
#endif

#define glEnable            wc_glEnable
#define glDisable           wc_glDisable
#define glColor3f           wc_glColor3f
#define glColor4f           wc_glColor4f
#define glLightfv           wc_glLightfv
#define glColorMaterial     wc_glColorMaterial
#define glNormal3f          wc_glNormal3f
#define glShadeModel        wc_glShadeModel
#define gluBuild2DMipmaps   wc_gluBuild2DMipmaps
#define gluPerspective      wc_gluPerspective
#define gluLookAt           wc_gluLookAt
#define gluOrtho2D          wc_gluOrtho2D
#define glRasterPos2f       wc_glRasterPos2f
#define glutBitmapCharacter wc_glutBitmapCharacter
#define glutBitmapWidth     wc_glutBitmapWidth
#define glutSolidCube       wc_glutSolidCube
#define glutSolidSphere     wc_glutSolidSphere
#define glutSolidCone       wc_glutSolidCone
#define glutSolidTorus      wc_glutSolidTorus
#define GLUquadric          WcQuadric
#define gluNewQuadric       wc_gluNewQuadric
#define gluDeleteQuadric    wc_gluDeleteQuadric
#define gluCylinder         wc_gluCylinder
#define gluDisk             wc_gluDisk

#endif
