#pragma once
#include "Vec3.h"
#include <vector>

struct Particle {
    Vec3 pos;
    Vec3 vel;
    float life;
    float maxLife;
    float r, g, b;
    float size;
};

class ParticleSystem {
public:
    void emitBurst(Vec3 origin, int count, float r, float g, float b, float speed = 3.5f);
    void emitDust(Vec3 origin);
    void update(float dt);
    void draw() const;
    void clear() { particles.clear(); }

private:
    std::vector<Particle> particles;
};
