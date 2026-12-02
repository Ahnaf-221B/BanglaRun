// Implementation of the web compatibility layer (see webcompat.h).
// Compiled with -DWC_IMPL so the redirect macros don't apply here and the
// real GL entry points are reachable.
#ifndef WC_IMPL
#define WC_IMPL
#endif
#include <GL/glut.h>
#include <GL/glu.h>
#include <GLES2/gl2.h>
#include <cmath>
#include <vector>
#include "font_atlas.h"

namespace {
    bool g_lighting = false, g_light0 = false;
    float g_color[4] = { 1, 1, 1, 1 };
    float g_lightAmb[4] = { 0, 0, 0, 1 };
    float g_lightDif[4] = { 1, 1, 1, 1 };
    float g_lightPosEye[4] = { 0, 0, 1, 0 };
    const float kGlobalAmbient = 0.2f; // GL default light-model ambient

    // Per-shape cached transform (column-major modelview + normal matrix).
    float M[16];
    float N[9];
    bool litShape = false;

    void beginShape() {
        litShape = g_lighting && g_light0;
        if (!litShape) { ::glColor4f(g_color[0], g_color[1], g_color[2], g_color[3]); return; }
        glGetFloatv(GL_MODELVIEW_MATRIX, M);
        // Normal matrix = inverse-transpose of upper-left 3x3.
        float a = M[0], b = M[4], c = M[8];
        float d = M[1], e = M[5], f = M[9];
        float g = M[2], h = M[6], i = M[10];
        float A = e * i - f * h, B = -(d * i - f * g), C = d * h - e * g;
        float det = a * A + b * B + c * C;
        if (fabsf(det) < 1e-12f) det = 1e-12f;
        float inv = 1.0f / det;
        // cofactor matrix / det == inverse-transpose
        N[0] = A * inv;                    N[1] = B * inv;                    N[2] = C * inv;
        N[3] = -(b * i - c * h) * inv;     N[4] = (a * i - c * g) * inv;      N[5] = -(a * h - b * g) * inv;
        N[6] = (b * f - c * e) * inv;      N[7] = -(a * f - c * d) * inv;     N[8] = (a * e - b * d) * inv;
    }

    void endShape() { ::glColor4f(g_color[0], g_color[1], g_color[2], g_color[3]); }

    // Emit one vertex (inside glBegin) with CPU lighting when enabled.
    void vtx(float nx, float ny, float nz, float x, float y, float z, float u, float v) {
        if (litShape) {
            float ex = M[0] * x + M[4] * y + M[8] * z + M[12];
            float ey = M[1] * x + M[5] * y + M[9] * z + M[13];
            float ez = M[2] * x + M[6] * y + M[10] * z + M[14];
            // N holds the cofactor matrix row-major; cofactor(M) * n is
            // parallel to inverse-transpose(M) * n (normalized below).
            float tx = N[0] * nx + N[1] * ny + N[2] * nz;
            float ty = N[3] * nx + N[4] * ny + N[5] * nz;
            float tz = N[6] * nx + N[7] * ny + N[8] * nz;
            float nl = sqrtf(tx * tx + ty * ty + tz * tz);
            if (nl > 0) { tx /= nl; ty /= nl; tz /= nl; }
            float lx, ly, lz;
            if (g_lightPosEye[3] == 0.0f) { lx = g_lightPosEye[0]; ly = g_lightPosEye[1]; lz = g_lightPosEye[2]; }
            else { lx = g_lightPosEye[0] - ex; ly = g_lightPosEye[1] - ey; lz = g_lightPosEye[2] - ez; }
            float ll = sqrtf(lx * lx + ly * ly + lz * lz);
            if (ll > 0) { lx /= ll; ly /= ll; lz /= ll; }
            float dif = tx * lx + ty * ly + tz * lz;
            if (dif < 0) dif = 0;
            float out[3];
            for (int k = 0; k < 3; ++k) {
                float s = kGlobalAmbient + g_lightAmb[k] + g_lightDif[k] * dif;
                float cc = g_color[k] * s;
                out[k] = cc > 1.0f ? 1.0f : cc;
            }
            ::glColor4f(out[0], out[1], out[2], g_color[3]);
        }
        glTexCoord2f(u, v);
        glVertex3f(x, y, z); // normals not sent: lighting is done above

    }

    // ---- text ------------------------------------------------------------
    float g_rasterX = 0, g_rasterY = 0;
    float g_rasterColor[4] = { 1, 1, 1, 1 };
    GLuint g_fontTex = 0;

    int fontIndex(void* font) {
        // atlas order: Helvetica 12, Helvetica 18, Times Roman 24
        if (font == GLUT_BITMAP_HELVETICA_12 || font == GLUT_BITMAP_HELVETICA_10) return 0;
        if (font == GLUT_BITMAP_TIMES_ROMAN_24) return 2;
        return 1; // Helvetica 18 and anything else
    }

    void ensureFontTexture() {
        if (g_fontTex) return;
        std::vector<unsigned char> rgba(WC_ATLAS_W * WC_ATLAS_H * 4);
        for (int i = 0; i < WC_ATLAS_W * WC_ATLAS_H; ++i) {
            rgba[i * 4 + 0] = rgba[i * 4 + 1] = rgba[i * 4 + 2] = 255;
            rgba[i * 4 + 3] = WC_ATLAS[i];
        }
        GLint prev = 0;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &prev);
        glGenTextures(1, &g_fontTex);
        glBindTexture(GL_TEXTURE_2D, g_fontTex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, WC_ATLAS_W, WC_ATLAS_H, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
        glBindTexture(GL_TEXTURE_2D, (GLuint)prev);
    }
}

struct WcQuadric { int unused; };

// Font handles referenced by the GLUT_BITMAP_* macros (only their addresses matter).
extern "C" {
void* glutStrokeRoman; void* glutStrokeMonoRoman;
void* glutBitmap9By15; void* glutBitmap8By13;
void* glutBitmapTimesRoman10; void* glutBitmapTimesRoman24;
void* glutBitmapHelvetica10; void* glutBitmapHelvetica12; void* glutBitmapHelvetica18;
}

extern "C" {

void wc_glEnable(GLenum cap) {
    if (cap == GL_LIGHTING) { g_lighting = true; return; }
    if (cap == GL_LIGHT0) { g_light0 = true; return; }
    if (cap == GL_COLOR_MATERIAL || cap == GL_NORMALIZE) return;
    glEnable(cap);
}

void wc_glDisable(GLenum cap) {
    if (cap == GL_LIGHTING) { g_lighting = false; return; }
    if (cap == GL_LIGHT0) { g_light0 = false; return; }
    if (cap == GL_COLOR_MATERIAL || cap == GL_NORMALIZE) return;
    glDisable(cap);
}

void wc_glColor4f(GLfloat r, GLfloat g, GLfloat b, GLfloat a) {
    g_color[0] = r; g_color[1] = g; g_color[2] = b; g_color[3] = a;
    glColor4f(r, g, b, a);
}
void wc_glColor3f(GLfloat r, GLfloat g, GLfloat b) { wc_glColor4f(r, g, b, 1.0f); }

void wc_glLightfv(GLenum light, GLenum pname, const GLfloat* p) {
    if (light != GL_LIGHT0) return;
    if (pname == GL_AMBIENT) { for (int i = 0; i < 4; ++i) g_lightAmb[i] = p[i]; }
    else if (pname == GL_DIFFUSE) { for (int i = 0; i < 4; ++i) g_lightDif[i] = p[i]; }
    else if (pname == GL_POSITION) {
        // Like real GL: store the position in eye space using the current modelview.
        float m[16];
        glGetFloatv(GL_MODELVIEW_MATRIX, m);
        for (int r = 0; r < 4; ++r)
            g_lightPosEye[r] = m[r] * p[0] + m[4 + r] * p[1] + m[8 + r] * p[2] + m[12 + r] * p[3];
    }
}

void wc_glColorMaterial(GLenum, GLenum) {}

// Camera helpers built from the textbook GLU formulas and applied with
// glMultMatrixf (Emscripten's versions overwrite the matrix and misbehave).
void wc_gluPerspective(GLdouble fovy, GLdouble aspect, GLdouble zNear, GLdouble zFar) {
    double f = 1.0 / tan(fovy * M_PI / 360.0);
    GLfloat m[16] = { 0 };
    m[0] = (GLfloat)(f / aspect);
    m[5] = (GLfloat)f;
    m[10] = (GLfloat)((zFar + zNear) / (zNear - zFar));
    m[11] = -1.0f;
    m[14] = (GLfloat)((2.0 * zFar * zNear) / (zNear - zFar));
    glMultMatrixf(m);
}

void wc_gluLookAt(GLdouble ex, GLdouble ey, GLdouble ez, GLdouble cx, GLdouble cy, GLdouble cz,
                  GLdouble ux, GLdouble uy, GLdouble uz) {
    double fx = cx - ex, fy = cy - ey, fz = cz - ez;
    double fl = sqrt(fx * fx + fy * fy + fz * fz); fx /= fl; fy /= fl; fz /= fl;
    // s = f x up
    double sx = fy * uz - fz * uy, sy = fz * ux - fx * uz, sz = fx * uy - fy * ux;
    double sl = sqrt(sx * sx + sy * sy + sz * sz); sx /= sl; sy /= sl; sz /= sl;
    // u = s x f
    double vx = sy * fz - sz * fy, vy = sz * fx - sx * fz, vz = sx * fy - sy * fx;
    GLfloat m[16] = {
        (GLfloat)sx, (GLfloat)vx, (GLfloat)-fx, 0,
        (GLfloat)sy, (GLfloat)vy, (GLfloat)-fy, 0,
        (GLfloat)sz, (GLfloat)vz, (GLfloat)-fz, 0,
        0, 0, 0, 1 };
    glMultMatrixf(m);
    glTranslatef((GLfloat)-ex, (GLfloat)-ey, (GLfloat)-ez);
}

void wc_gluOrtho2D(GLdouble l, GLdouble r, GLdouble b, GLdouble t) {
    glOrtho(l, r, b, t, -1.0, 1.0);
}
void wc_glNormal3f(GLfloat, GLfloat, GLfloat) {}
void wc_glShadeModel(GLenum) {}

int wc_gluBuild2DMipmaps(GLenum target, GLint, GLsizei w, GLsizei h,
                         GLenum format, GLenum type, const void* data) {
    glTexImage2D(target, 0, format, w, h, 0, format, type, data);
    glGenerateMipmap(target);
    return 0;
}

// ---- bitmap text ---------------------------------------------------------
void wc_glRasterPos2f(GLfloat x, GLfloat y) {
    // The game only positions text in a pixel-space ortho projection with
    // an identity modelview, so raster coordinates are window pixels.
    g_rasterX = x; g_rasterY = y;
    for (int i = 0; i < 4; ++i) g_rasterColor[i] = g_color[i];
}

int wc_glutBitmapWidth(void* font, int c) {
    if (c < 32 || c > 126) return 0;
    return WC_GLYPHS[fontIndex(font)][c - 32].adv;
}

void wc_glutBitmapCharacter(void* font, int c) {
    if (c < 32 || c > 126) return;
    const WcGlyph& g = WC_GLYPHS[fontIndex(font)][c - 32];
    if (g.w > 0 && g.h > 0) {
        ensureFontTexture();
        float x0 = floorf(g_rasterX + 0.5f) + g.xoff, x1 = x0 + g.w;
        float y1 = floorf(g_rasterY + 0.5f) + g.top, y0 = y1 - g.h;
        float u0 = g.x / (float)WC_ATLAS_W, u1 = (g.x + g.w) / (float)WC_ATLAS_W;
        float v0 = g.y / (float)WC_ATLAS_H, v1 = (g.y + g.h) / (float)WC_ATLAS_H;
        GLboolean texOn = glIsEnabled(GL_TEXTURE_2D);
        GLint prev = 0;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &prev);
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, g_fontTex);
        glColor4f(g_rasterColor[0], g_rasterColor[1], g_rasterColor[2], g_rasterColor[3]);
        glBegin(GL_QUADS);
        glTexCoord2f(u0, v1); glVertex2f(x0, y0);
        glTexCoord2f(u1, v1); glVertex2f(x1, y0);
        glTexCoord2f(u1, v0); glVertex2f(x1, y1);
        glTexCoord2f(u0, v0); glVertex2f(x0, y1);
        glEnd();
        glBindTexture(GL_TEXTURE_2D, (GLuint)prev);
        if (!texOn) glDisable(GL_TEXTURE_2D);
        glColor4f(g_color[0], g_color[1], g_color[2], g_color[3]);
    }
    g_rasterX += g.adv;
}

// ---- solid shapes (same geometry conventions as freeglut / GLU) -----------
void wc_glutSolidCube(GLdouble size) {
    float s = (float)size * 0.5f;
    static const float n[6][3] = { {1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1} };
    beginShape();
    glBegin(GL_TRIANGLES);
    for (int f = 0; f < 6; ++f) {
        float nx = n[f][0], ny = n[f][1], nz = n[f][2];
        // two tangent axes for this face
        // x faces use +z as the u axis, y/z faces use +x
        float ux = (nx != 0) ? 0.0f : 1.0f, uy = 0.0f, uz = (nx != 0) ? 1.0f : 0.0f;
        // v = n x u
        float vx = ny * uz - nz * uy, vy = nz * ux - nx * uz, vz = nx * uy - ny * ux;
        float P[4][3], UV[4][2] = { {0,0},{1,0},{1,1},{0,1} };
        float su[4] = { -1, 1, 1, -1 }, sv[4] = { -1, -1, 1, 1 };
        for (int k = 0; k < 4; ++k) {
            P[k][0] = (nx + ux * su[k] + vx * sv[k]) * s;
            P[k][1] = (ny + uy * su[k] + vy * sv[k]) * s;
            P[k][2] = (nz + uz * su[k] + vz * sv[k]) * s;
        }
        int idx[6] = { 0, 1, 2, 0, 2, 3 };
        for (int t = 0; t < 6; ++t) {
            int k = idx[t];
            vtx(nx, ny, nz, P[k][0], P[k][1], P[k][2], UV[k][0], UV[k][1]);
        }
    }
    glEnd();
    endShape();
}

void wc_glutSolidSphere(GLdouble radius, GLint slices, GLint stacks) {
    float r = (float)radius;
    beginShape();
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < stacks; ++i) {
        float p0 = (float)M_PI * i / stacks, p1 = (float)M_PI * (i + 1) / stacks;
        for (int j = 0; j < slices; ++j) {
            float t0 = 2.0f * (float)M_PI * j / slices, t1 = 2.0f * (float)M_PI * (j + 1) / slices;
            float pp[4][2] = { {p0,t0},{p0,t1},{p1,t1},{p1,t0} };
            float uv[4][2] = { {j / (float)slices, i / (float)stacks}, {(j + 1) / (float)slices, i / (float)stacks},
                               {(j + 1) / (float)slices, (i + 1) / (float)stacks}, {j / (float)slices, (i + 1) / (float)stacks} };
            int idx[6] = { 0, 2, 1, 0, 3, 2 };
            for (int t = 0; t < 6; ++t) {
                int k = idx[t];
                float nx = sinf(pp[k][0]) * cosf(pp[k][1]);
                float ny = sinf(pp[k][0]) * sinf(pp[k][1]);
                float nz = cosf(pp[k][0]);
                vtx(nx, ny, nz, nx * r, ny * r, nz * r, uv[k][0], uv[k][1]);
            }
        }
    }
    glEnd();
    endShape();
}

void wc_glutSolidCone(GLdouble base, GLdouble height, GLint slices, GLint) {
    float b = (float)base, h = (float)height;
    float nlen = sqrtf(h * h + b * b);
    float nr = h / nlen, nzc = b / nlen;
    beginShape();
    glBegin(GL_TRIANGLES);
    for (int j = 0; j < slices; ++j) {
        float t0 = 2.0f * (float)M_PI * j / slices, t1 = 2.0f * (float)M_PI * (j + 1) / slices;
        float tm = 0.5f * (t0 + t1);
        // side
        vtx(cosf(t0) * nr, sinf(t0) * nr, nzc, cosf(t0) * b, sinf(t0) * b, 0, 0, 0);
        vtx(cosf(t1) * nr, sinf(t1) * nr, nzc, cosf(t1) * b, sinf(t1) * b, 0, 1, 0);
        vtx(cosf(tm) * nr, sinf(tm) * nr, nzc, 0, 0, h, 0.5f, 1);
        // base (faces -z)
        vtx(0, 0, -1, 0, 0, 0, 0.5f, 0.5f);
        vtx(0, 0, -1, cosf(t1) * b, sinf(t1) * b, 0, 1, 0);
        vtx(0, 0, -1, cosf(t0) * b, sinf(t0) * b, 0, 0, 0);
    }
    glEnd();
    endShape();
}

void wc_glutSolidTorus(GLdouble inner, GLdouble outer, GLint sides, GLint rings) {
    float r = (float)inner, R = (float)outer;
    beginShape();
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < rings; ++i) {
        float t0 = 2.0f * (float)M_PI * i / rings, t1 = 2.0f * (float)M_PI * (i + 1) / rings;
        for (int j = 0; j < sides; ++j) {
            float p0 = 2.0f * (float)M_PI * j / sides, p1 = 2.0f * (float)M_PI * (j + 1) / sides;
            float tp[4][2] = { {t0,p0},{t1,p0},{t1,p1},{t0,p1} };
            int idx[6] = { 0, 1, 2, 0, 2, 3 };
            for (int t = 0; t < 6; ++t) {
                int k = idx[t];
                float th = tp[k][0], ph = tp[k][1];
                float nx = cosf(ph) * cosf(th), ny = cosf(ph) * sinf(th), nz = sinf(ph);
                vtx(nx, ny, nz, (R + r * cosf(ph)) * cosf(th), (R + r * cosf(ph)) * sinf(th), r * sinf(ph), 0, 0);
            }
        }
    }
    glEnd();
    endShape();
}

WcQuadric* wc_gluNewQuadric(void) { return new WcQuadric(); }
void wc_gluDeleteQuadric(WcQuadric* q) { delete q; }

void wc_gluCylinder(WcQuadric*, GLdouble base, GLdouble top, GLdouble height, GLint slices, GLint stacks) {
    float b = (float)base, tp = (float)top, h = (float)height;
    if (stacks < 1) stacks = 1;
    float nz = (b - tp) / (h != 0 ? h : 1);
    beginShape();
    glBegin(GL_TRIANGLES);
    for (int s = 0; s < stacks; ++s) {
        float z0 = h * s / stacks, z1 = h * (s + 1) / stacks;
        float r0 = b + (tp - b) * s / stacks, r1 = b + (tp - b) * (s + 1) / stacks;
        for (int j = 0; j < slices; ++j) {
            float a0 = 2.0f * (float)M_PI * j / slices, a1 = 2.0f * (float)M_PI * (j + 1) / slices;
            float P[4][4] = { {a0, r0, z0, 0}, {a1, r0, z0, 0}, {a1, r1, z1, 0}, {a0, r1, z1, 0} };
            int idx[6] = { 0, 1, 2, 0, 2, 3 };
            for (int t = 0; t < 6; ++t) {
                int k = idx[t];
                float a = P[k][0], rr = P[k][1], z = P[k][2];
                vtx(cosf(a), sinf(a), nz, cosf(a) * rr, sinf(a) * rr, z, j / (float)slices, z / (h != 0 ? h : 1));
            }
        }
    }
    glEnd();
    endShape();
}

void wc_gluDisk(WcQuadric*, GLdouble inner, GLdouble outer, GLint slices, GLint) {
    float ri = (float)inner, ro = (float)outer;
    beginShape();
    glBegin(GL_TRIANGLES);
    for (int j = 0; j < slices; ++j) {
        float a0 = 2.0f * (float)M_PI * j / slices, a1 = 2.0f * (float)M_PI * (j + 1) / slices;
        float P[4][2] = { {cosf(a0) * ri, sinf(a0) * ri}, {cosf(a0) * ro, sinf(a0) * ro},
                          {cosf(a1) * ro, sinf(a1) * ro}, {cosf(a1) * ri, sinf(a1) * ri} };
        int idx[6] = { 0, 1, 2, 0, 2, 3 };
        for (int t = 0; t < 6; ++t) {
            int k = idx[t];
            vtx(0, 0, 1, P[k][0], P[k][1], 0, 0.5f + P[k][0] / (2 * ro), 0.5f + P[k][1] / (2 * ro));
        }
    }
    glEnd();
    endShape();
}

} // extern "C"

// Entry-point shim: some Emscripten builds (e.g. Debian/Ubuntu's 3.1.6
// package) ship a libc without the glue that maps the symbol "main" (called
// by the JS runtime) to clang's renamed `int main(int, char**)`
// (__main_argc_argv). Weak, so a toolchain that has the glue wins.
extern "C" int __main_argc_argv(int argc, char** argv);
extern "C" int wc_entry(int argc, char** argv) __asm__("main");
extern "C" __attribute__((weak)) int wc_entry(int argc, char** argv) { return __main_argc_argv(argc, argv); }
