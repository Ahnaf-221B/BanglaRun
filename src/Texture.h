#pragma once
// All textures are generated procedurally in-memory (no image files, no
// internet access required) and uploaded straight to the GPU with
// glTexImage2D. This keeps the project dependency-free while still giving
// the track real surface detail instead of flat vertex colors.

typedef unsigned int GLuint;

namespace Textures {
    // Call once after the GL context exists (Game::init).
    void init();

    GLuint ground();   // warm sandstone flagstone tiles
    GLuint pillar();    // carved stone / brick temple column
    GLuint sky();       // horizon gradient with sun glow + cloud band
    GLuint boulder();   // mottled rock
    GLuint jersey();     // subtle cloth weave used to shade character kits
}
