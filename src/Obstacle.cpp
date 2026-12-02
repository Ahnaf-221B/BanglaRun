#include "Obstacle.h"
#include "Texture.h"
#include <initializer_list>
#include <cmath>
#include <algorithm>
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

static constexpr float LANE_WIDTH = 2.4f;

Obstacle::Obstacle(ObstacleType t, int ln, float zPos)
    : type(t), lane(ln), x(ln * LANE_WIDTH), z(zPos), passed(false), animTime(0.0f) {}

void Obstacle::update(float dt) { animTime += dt; }

bool Obstacle::isDangerousNow() const {
    if (type != ObstacleType::SPIKE_TRAP) return true;
    // Spikes are up (dangerous) ~55% of a ~1.6s cycle, telegraphed by the
    // rising/falling animation in draw().
    float phase = fmodf(animTime, 1.6f) / 1.6f;
    return phase < 0.55f;
}

AABB Obstacle::getAABB() const {
    AABB box;
    box.minX = x - 0.7f; box.maxX = x + 0.7f;
    box.minZ = z - 0.35f; box.maxZ = z + 0.35f;

    switch (type) {
        case ObstacleType::GROUND_BARRIER:
            box.minY = 0.0f; box.maxY = 0.75f;
            break;
        case ObstacleType::OVERHEAD_BAR:
            box.minY = 1.15f; box.maxY = 2.2f;
            break;
        case ObstacleType::SIDE_PILLAR:
            box.minY = 0.0f; box.maxY = 2.4f;
            break;
        case ObstacleType::ROLLING_BOULDER:
            box.minX = x - 0.9f; box.maxX = x + 0.9f;
            box.minY = 0.0f; box.maxY = 1.8f;
            break;
        case ObstacleType::SPIKE_TRAP:
            if (!isDangerousNow()) { box.minY = 0.0f; box.maxY = 0.0f; }
            else { box.minY = 0.0f; box.maxY = 0.55f; }
            break;
    }
    return box;
}

void Obstacle::draw() const {
    glPushMatrix();
    glTranslatef(x, 0, z);

    switch (type) {
        case ObstacleType::GROUND_BARRIER: {
            glColor3f(0.75f, 0.55f, 0.15f);
            glPushMatrix();
            glTranslatef(0, 0.35f, 0);
            glScalef(1.3f, 0.7f, 0.5f);
            glutSolidCube(1.0);
            glPopMatrix();
            glColor3f(0.5f, 0.35f, 0.08f);
            glPushMatrix();
            glTranslatef(0, 0.72f, 0);
            glScalef(1.4f, 0.08f, 0.6f);
            glutSolidCube(1.0);
            glPopMatrix();
            break;
        }
        case ObstacleType::OVERHEAD_BAR: {
            glColor3f(0.5f, 0.15f, 0.15f);
            for (float side : {-1.0f, 1.0f}) {
                glPushMatrix();
                glTranslatef(side * 0.6f, 0.9f, 0);
                glScalef(0.15f, 1.8f, 0.15f);
                glutSolidCube(1.0);
                glPopMatrix();
            }
            glPushMatrix();
            glTranslatef(0, 1.65f, 0);
            glScalef(1.5f, 0.3f, 0.3f);
            glutSolidCube(1.0);
            glPopMatrix();
            break;
        }
        case ObstacleType::SIDE_PILLAR: {
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, Textures::pillar());
            glColor3f(1, 1, 1);
            glPushMatrix();
            glTranslatef(0, 1.2f, 0);
            glScalef(1.2f, 2.4f, 1.2f);
            glutSolidCube(1.0);
            glPopMatrix();
            glDisable(GL_TEXTURE_2D);
            glColor3f(0.3f, 0.3f, 0.35f);
            glPushMatrix();
            glTranslatef(0, 2.45f, 0);
            glScalef(1.4f, 0.15f, 1.4f);
            glutSolidCube(1.0);
            glPopMatrix();
            break;
        }
        case ObstacleType::ROLLING_BOULDER: {
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, Textures::boulder());
            glColor3f(1, 1, 1);
            glPushMatrix();
            glTranslatef(0, 0.9f, 0);
            glRotatef(animTime * 260.0f, 1, 0.3f, 0);
            glutSolidSphere(0.9, 18, 18);
            glPopMatrix();
            glDisable(GL_TEXTURE_2D);
            break;
        }
        case ObstacleType::SPIKE_TRAP: {
            float phase = fmodf(animTime, 1.6f) / 1.6f;
            // Smooth pop up/down so the danger window is readable in time
            // to react, rather than snapping instantly.
            float raise = phase < 0.55f
                ? std::min(1.0f, phase / 0.15f)
                : std::max(0.0f, 1.0f - (phase - 0.55f) / 0.15f);
            glColor3f(0.55f, 0.1f, 0.1f);
            for (int i = -1; i <= 1; ++i) {
                glPushMatrix();
                glTranslatef(i * 0.35f, 0.25f * raise, 0);
                glScalef(0.18f, 0.55f * raise + 0.02f, 0.18f);
                glutSolidCone(0.5, 1.0, 6, 1);
                glPopMatrix();
            }
            glColor3f(0.35f, 0.32f, 0.28f);
            glPushMatrix();
            glTranslatef(0, 0.02f, 0);
            glScalef(1.3f, 0.04f, 0.7f);
            glutSolidCube(1.0);
            glPopMatrix();
            break;
        }
    }

    glPopMatrix();
}
