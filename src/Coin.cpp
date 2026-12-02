#include "Coin.h"
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif
#include <cstdlib>

static constexpr float LANE_WIDTH = 2.4f;

Coin::Coin(int ln, float zPos, float yOffset)
    : lane(ln), x(ln * LANE_WIDTH), y(yOffset), z(zPos), collected(false) {
    spinAngle = (float)(rand() % 360);
    bobPhase = (float)(rand() % 100) * 0.01f * 6.28f;
}

void Coin::update(float dt) {
    spinAngle += dt * 180.0f;
    if (spinAngle > 360.0f) spinAngle -= 360.0f;
    bobPhase += dt * 4.0f;
}

AABB Coin::getAABB() const {
    AABB box;
    box.minX = x - 0.35f; box.maxX = x + 0.35f;
    box.minY = y - 0.35f; box.maxY = y + 0.35f;
    box.minZ = z - 0.35f; box.maxZ = z + 0.35f;
    return box;
}

void Coin::draw() const {
    if (collected) return;
    glPushMatrix();
    float bob = sinf(bobPhase) * 0.08f;
    glTranslatef(x, y + bob, z);
    glRotatef(spinAngle, 0, 1, 0);
    glRotatef(90, 1, 0, 0);

    glColor3f(1.0f, 0.85f, 0.1f);
    GLUquadric* q = gluNewQuadric();
    gluCylinder(q, 0.28, 0.28, 0.08, 16, 1);
    gluDisk(q, 0.0, 0.28, 16, 1);
    glTranslatef(0, 0, 0.08f);
    gluDisk(q, 0.0, 0.28, 16, 1);
    gluDeleteQuadric(q);

    glPopMatrix();
}
