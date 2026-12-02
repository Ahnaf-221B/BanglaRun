#include "Track.h"
#include "Texture.h"
#include <initializer_list>
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif
#include <cstdlib>
#include <algorithm>
#include <cmath>

static constexpr float LANE_WIDTH = 2.4f;

Track::Track() { reset(); }

void Track::reset() {
    obstacles.clear();
    coins.clear();
    nextSpawnZ = -12.0f;
    tileScrollZ = 0.0f;
    // Pre-generate some segments so the world isn't empty at start
    while (nextSpawnZ > SPAWN_AHEAD * 1.5f) generateSegment();
}

void Track::generateSegment() {
    float z = nextSpawnZ;
    int pattern = rand() % 7;

    switch (pattern) {
        case 0: { // single ground barrier in a random lane, coins in the others
            int blockedLane = rand() % 3 - 1;
            obstacles.emplace_back(ObstacleType::GROUND_BARRIER, blockedLane, z);
            for (int lane = -1; lane <= 1; ++lane) {
                if (lane == blockedLane) continue;
                coins.emplace_back(lane, z);
            }
            break;
        }
        case 1: { // overhead bar across all lanes forces a slide, reward coins low
            for (int lane = -1; lane <= 1; ++lane) {
                obstacles.emplace_back(ObstacleType::OVERHEAD_BAR, lane, z);
                coins.emplace_back(lane, z, 0.35f);
            }
            break;
        }
        case 2: { // side pillar blocking one or two lanes
            int blockedLane = rand() % 3 - 1;
            obstacles.emplace_back(ObstacleType::SIDE_PILLAR, blockedLane, z);
            if (rand() % 2 == 0) {
                int second = (blockedLane == -1) ? 0 : (blockedLane == 1 ? 0 : (rand() % 2 == 0 ? -1 : 1));
                if (second != blockedLane) obstacles.emplace_back(ObstacleType::SIDE_PILLAR, second, z);
            }
            break;
        }
        case 3: { // coin arc (jump arc) in one lane, no obstacle
            int lane = rand() % 3 - 1;
            for (int i = 0; i < 5; ++i) {
                float cz = z - i * 1.1f;
                float height = 0.9f + sinf(i * 0.6f) * 0.6f;
                coins.emplace_back(lane, cz, height);
            }
            break;
        }
        case 4: { // rolling boulder chases down one lane -- must switch out
            int blockedLane = rand() % 3 - 1;
            obstacles.emplace_back(ObstacleType::ROLLING_BOULDER, blockedLane, z);
            for (int lane = -1; lane <= 1; ++lane) {
                if (lane == blockedLane) continue;
                coins.emplace_back(lane, z - 1.0f);
            }
            break;
        }
        case 5: { // spike traps across the lanes, timing-based jump
            for (int lane = -1; lane <= 1; ++lane) {
                obstacles.emplace_back(ObstacleType::SPIKE_TRAP, lane, z);
            }
            break;
        }
        default: { // straight coin row, easy breather segment
            int lane = rand() % 3 - 1;
            for (int i = 0; i < 4; ++i) {
                coins.emplace_back(lane, z - i * 1.4f);
            }
            break;
        }
    }

    nextSpawnZ -= SEGMENT_LENGTH;
}

void Track::update(float dt, float scrollSpeed) {
    float dz = scrollSpeed * dt; // world moves toward the (stationary) player/camera

    tileScrollZ += dz;
    nextSpawnZ += dz;

    for (auto& o : obstacles) { o.z += dz; o.update(dt); }
    for (auto& c : coins) { c.z += dz; c.update(dt); }

    while (nextSpawnZ > SPAWN_AHEAD) generateSegment();

    obstacles.erase(std::remove_if(obstacles.begin(), obstacles.end(),
        [](const Obstacle& o) { return o.z > DESPAWN_BEHIND; }), obstacles.end());
    coins.erase(std::remove_if(coins.begin(), coins.end(),
        [](const Coin& c) { return c.z > DESPAWN_BEHIND || c.collected; }), coins.end());
}

void Track::drawGround() const {
    glDisable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, Textures::ground());
    glColor3f(1, 1, 1);

    float startZ = 10.0f;
    float endZ = SPAWN_AHEAD - 5.0f;
    float tileLen = 3.0f;
    int tileIndexStart = (int)floor(startZ / tileLen);
    int tileIndexEnd = (int)floor(endZ / tileLen);

    float shift = fmodf(tileScrollZ, tileLen * 2.0f);
    for (int i = tileIndexEnd; i <= tileIndexStart; ++i) {
        float z0 = i * tileLen + shift;
        float z1 = z0 + tileLen;

        glBegin(GL_QUADS);
        glNormal3f(0, 1, 0);
        glTexCoord2f(0, 0); glVertex3f(-LANE_WIDTH * 1.5f, 0, z0);
        glTexCoord2f(1, 0); glVertex3f(LANE_WIDTH * 1.5f, 0, z0);
        glTexCoord2f(1, 1); glVertex3f(LANE_WIDTH * 1.5f, 0, z1);
        glTexCoord2f(0, 1); glVertex3f(-LANE_WIDTH * 1.5f, 0, z1);
        glEnd();
    }
    glDisable(GL_TEXTURE_2D);

    // Lane divider lines
    glColor3f(0.85f, 0.8f, 0.6f);
    for (float laneX : {-LANE_WIDTH * 0.5f, LANE_WIDTH * 0.5f}) {
        glBegin(GL_QUADS);
        glVertex3f(laneX - 0.03f, 0.01f, startZ);
        glVertex3f(laneX + 0.03f, 0.01f, startZ);
        glVertex3f(laneX + 0.03f, 0.01f, endZ);
        glVertex3f(laneX - 0.03f, 0.01f, endZ);
        glEnd();
    }
    glEnable(GL_LIGHTING);
}

void Track::drawSideDecor() const {
    // Temple-style pillars along the sides for atmosphere, now with a real
    // carved-stone texture instead of a flat color.
    float startZ = 8.0f;
    float endZ = SPAWN_AHEAD - 5.0f;
    float spacing = 6.0f;
    int startI = (int)floor(startZ / spacing);
    int endI = (int)floor(endZ / spacing);

    float shift = fmodf(tileScrollZ, spacing);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, Textures::pillar());
    glColor3f(1, 1, 1);
    for (int i = endI; i <= startI; ++i) {
        float z = i * spacing + shift;
        for (float side : {-1.0f, 1.0f}) {
            glPushMatrix();
            glTranslatef(side * LANE_WIDTH * 1.9f, 1.5f, z);
            glScalef(0.6f, 3.0f, 0.6f);
            glutSolidCube(1.0);
            glPopMatrix();
        }
    }
    glDisable(GL_TEXTURE_2D);
}

void Track::drawStadium() const {
    // Distant, cheap "stadium" silhouette (stands + floodlights) so the
    // horizon isn't empty sky -- kept low-poly since it's always far away.
    float startZ = 4.0f;
    float endZ = SPAWN_AHEAD - 20.0f;
    float spacing = 14.0f;
    int startI = (int)floor(startZ / spacing);
    int endI = (int)floor(endZ / spacing);
    float shift = fmodf(tileScrollZ, spacing);

    glDisable(GL_LIGHTING);
    for (int i = endI; i <= startI; ++i) {
        float z = i * spacing + shift;
        for (float side : {-1.0f, 1.0f}) {
            float bx = side * (LANE_WIDTH * 1.9f + 6.0f);
            // Stand block
            glColor3f(0.42f, 0.40f, 0.46f);
            glPushMatrix();
            glTranslatef(bx, 3.5f, z);
            glScalef(3.5f, 7.0f, 5.5f);
            glutSolidCube(1.0);
            glPopMatrix();
            // Floodlight mast + glowing head
            glColor3f(0.55f, 0.55f, 0.55f);
            glPushMatrix();
            glTranslatef(bx, 9.0f, z);
            glScalef(0.25f, 8.5f, 0.25f);
            glutSolidCube(1.0);
            glPopMatrix();
            glColor3f(1.0f, 0.98f, 0.85f);
            glPushMatrix();
            glTranslatef(bx, 13.2f, z);
            glScalef(1.3f, 0.5f, 0.9f);
            glutSolidCube(1.0);
            glPopMatrix();
        }
    }
    glEnable(GL_LIGHTING);
}

void Track::draw() const {
    drawStadium();
    drawGround();
    drawSideDecor();
    for (const auto& o : obstacles) o.draw();
    for (const auto& c : coins) c.draw();
}
