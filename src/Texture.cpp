#include "Texture.h"
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif
#include <vector>
#include <cmath>
#include <cstdlib>
#include <algorithm>

namespace {
    GLuint g_ground = 0, g_pillar = 0, g_sky = 0, g_boulder = 0, g_jersey = 0;

    // Deterministic cheap hash noise so textures look the same every run.
    float hashNoise(int x, int y, unsigned seed) {
        unsigned h = (unsigned)(x * 374761393 + y * 668265263) ^ seed;
        h = (h ^ (h >> 13)) * 1274126177u;
        h ^= (h >> 16);
        return (h & 0xFFFF) / 65535.0f;
    }

    float smoothNoise(float x, float y, unsigned seed) {
        int ix = (int)floorf(x), iy = (int)floorf(y);
        float fx = x - ix, fy = y - iy;
        float a = hashNoise(ix, iy, seed);
        float b = hashNoise(ix + 1, iy, seed);
        float c = hashNoise(ix, iy + 1, seed);
        float d = hashNoise(ix + 1, iy + 1, seed);
        float ux = fx * fx * (3 - 2 * fx);
        float uy = fy * fy * (3 - 2 * fy);
        return a + (b - a) * ux + (c - a) * uy + (a - b - c + d) * ux * uy;
    }

    GLuint upload(const std::vector<unsigned char>& px, int w, int h) {
        GLuint id;
        glGenTextures(1, &id);
        glBindTexture(GL_TEXTURE_2D, id);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, w, h, GL_RGB, GL_UNSIGNED_BYTE, px.data());
        return id;
    }

    void put(std::vector<unsigned char>& px, int w, int x, int y, unsigned char r, unsigned char g, unsigned char b) {
        int i = (y * w + x) * 3;
        px[i] = r; px[i + 1] = g; px[i + 2] = b;
    }

    GLuint buildGround() {
        const int N = 128;
        std::vector<unsigned char> px(N * N * 3);
        for (int y = 0; y < N; ++y) {
            for (int x = 0; x < N; ++x) {
                // Flagstone tiles: 32px blocks with mortar seams + noise speckle.
                int tx = x % 32, ty = y % 32;
                bool seam = (tx < 2 || ty < 2);
                float n = smoothNoise(x * 0.15f, y * 0.15f, 11) * 0.5f +
                          smoothNoise(x * 0.05f, y * 0.05f, 22) * 0.5f;
                float baseR = 0.62f, baseG = 0.50f, baseB = 0.35f;
                if (seam) { baseR = 0.34f; baseG = 0.27f; baseB = 0.18f; }
                float shade = 0.75f + n * 0.5f;
                put(px, N, x, y,
                    (unsigned char)std::min(255.0f, baseR * 255 * shade),
                    (unsigned char)std::min(255.0f, baseG * 255 * shade),
                    (unsigned char)std::min(255.0f, baseB * 255 * shade));
            }
        }
        return upload(px, N, N);
    }

    GLuint buildPillar() {
        const int N = 64;
        std::vector<unsigned char> px(N * N * 3);
        for (int y = 0; y < N; ++y) {
            for (int x = 0; x < N; ++x) {
                // Brick courses: offset every other row, dark mortar lines.
                int rowH = 8;
                int row = y / rowH;
                int off = (row % 2 == 0) ? 0 : 12;
                int bx = (x + off) % 24;
                bool mortar = (bx < 2) || (y % rowH < 1);
                float n = smoothNoise(x * 0.3f, y * 0.3f, 33);
                float baseR = 0.55f + n * 0.15f, baseG = 0.38f + n * 0.1f, baseB = 0.28f;
                if (mortar) { baseR = 0.30f; baseG = 0.28f; baseB = 0.25f; }
                put(px, N, x, y,
                    (unsigned char)(baseR * 255), (unsigned char)(baseG * 255), (unsigned char)(baseB * 255));
            }
        }
        return upload(px, N, N);
    }

    GLuint buildSky() {
        const int W = 64, H = 128;
        std::vector<unsigned char> px(W * H * 3);
        for (int y = 0; y < H; ++y) {
            float t = y / (float)(H - 1); // 0 = top, 1 = horizon
            // Warm horizon glow blending into deep blue zenith.
            float topR = 0.20f, topG = 0.38f, topB = 0.70f;
            float botR = 0.95f, botG = 0.75f, botB = 0.45f;
            float r = topR + (botR - topR) * t;
            float g = topG + (botG - topG) * t;
            float b = topB + (botB - topB) * t;
            for (int x = 0; x < W; ++x) {
                // Soft cloud band using low-frequency noise near the horizon.
                float cloud = smoothNoise(x * 0.2f, y * 0.2f, 77);
                float cloudMask = std::max(0.0f, (t - 0.35f)) * (cloud - 0.5f) * 0.6f;
                float rr = std::min(1.0f, r + cloudMask);
                float gg = std::min(1.0f, g + cloudMask);
                float bb = std::min(1.0f, b + cloudMask * 0.8f);
                put(px, W, x, y, (unsigned char)(rr * 255), (unsigned char)(gg * 255), (unsigned char)(bb * 255));
            }
        }
        return upload(px, W, H);
    }

    GLuint buildBoulder() {
        const int N = 64;
        std::vector<unsigned char> px(N * N * 3);
        for (int y = 0; y < N; ++y) {
            for (int x = 0; x < N; ++x) {
                float n = smoothNoise(x * 0.2f, y * 0.2f, 5) * 0.6f +
                          smoothNoise(x * 0.6f, y * 0.6f, 9) * 0.4f;
                float shade = 0.35f + n * 0.5f;
                put(px, N, x, y, (unsigned char)(shade * 150), (unsigned char)(shade * 130), (unsigned char)(shade * 115));
            }
        }
        return upload(px, N, N);
    }

    GLuint buildJersey() {
        const int N = 32;
        std::vector<unsigned char> px(N * N * 3);
        for (int y = 0; y < N; ++y) {
            for (int x = 0; x < N; ++x) {
                // Subtle diagonal weave so solid jersey colors aren't flat-shaded.
                float weave = ((x + y) % 4 < 2) ? 1.0f : 0.9f;
                unsigned char v = (unsigned char)(255 * weave);
                put(px, N, x, y, v, v, v);
            }
        }
        return upload(px, N, N);
    }
}

namespace Textures {
    void init() {
        if (g_ground) return; // already built
        g_ground = buildGround();
        g_pillar = buildPillar();
        g_sky = buildSky();
        g_boulder = buildBoulder();
        g_jersey = buildJersey();
    }
    GLuint ground()  { return g_ground; }
    GLuint pillar()  { return g_pillar; }
    GLuint sky()     { return g_sky; }
    GLuint boulder() { return g_boulder; }
    GLuint jersey()  { return g_jersey; }
}
