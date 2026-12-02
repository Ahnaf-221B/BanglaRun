#include "Particle.h"
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif
#include <cstdlib>
#include <algorithm>

static float randf(float lo, float hi) {
    return lo + (hi - lo) * (float(rand()) / float(RAND_MAX));
}

void ParticleSystem::emitBurst(Vec3 origin, int count, float r, float g, float b, float speed) {
    for (int i = 0; i < count; ++i) {
        Particle p;
        p.pos = origin;
        p.vel = Vec3(randf(-speed, speed), randf(0.5f, speed), randf(-speed, speed));
        p.maxLife = randf(0.4f, 0.9f);
        p.life = p.maxLife;
        p.r = r; p.g = g; p.b = b;
        p.size = randf(0.05f, 0.12f);
        particles.push_back(p);
    }
}

void ParticleSystem::emitDust(Vec3 origin) {
    Particle p;
    p.pos = origin + Vec3(randf(-0.2f, 0.2f), 0.05f, randf(-0.2f, 0.2f));
    p.vel = Vec3(randf(-0.3f, 0.3f), randf(0.3f, 0.8f), randf(0.5f, 1.2f));
    p.maxLife = randf(0.2f, 0.4f);
    p.life = p.maxLife;
    p.r = p.g = p.b = 0.6f;
    p.size = randf(0.04f, 0.09f);
    particles.push_back(p);
}

void ParticleSystem::update(float dt) {
    for (auto& p : particles) {
        p.vel.y -= 6.0f * dt;
        p.pos += p.vel * dt;
        p.life -= dt;
    }
    particles.erase(std::remove_if(particles.begin(), particles.end(),
        [](const Particle& p) { return p.life <= 0.0f; }), particles.end());
}

void ParticleSystem::draw() const {
    glDisable(GL_LIGHTING);
    for (const auto& p : particles) {
        float alpha = p.life / p.maxLife;
        glColor4f(p.r, p.g, p.b, alpha);
        glPushMatrix();
        glTranslatef(p.pos.x, p.pos.y, p.pos.z);
        glutSolidCube(p.size);
        glPopMatrix();
    }
    glEnable(GL_LIGHTING);
}
