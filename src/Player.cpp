#include "Player.h"
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif
#include <algorithm>

Player::Player() : skin(&CharacterRoster::get(0)) { reset(); }

void Player::reset() {
    x = 0.0f; y = 0.0f; z = 0.0f;
    lane = 0;
    targetX = 0.0f;
    velY = 0.0f;
    slideTimer = 0.0f;
    runTime = 0.0f;
    leanZ = 0.0f;
    bobOffset = 0.0f;
    invincibleTimer = 0.0f;
    blinkPhase = 0.0f;
    celebrateTimer = 0.0f;
    state = PlayerState::RUNNING;
    alive = true;
}

void Player::setSkin(const CharacterSkin& s) { skin = &s; }

void Player::moveLeft() {
    if (!alive) return;
    if (lane > -1) { lane--; targetX = lane * LANE_WIDTH; }
}

void Player::moveRight() {
    if (!alive) return;
    if (lane < 1) { lane++; targetX = lane * LANE_WIDTH; }
}

void Player::jump() {
    if (!alive) return;
    if (state == PlayerState::RUNNING) {
        state = PlayerState::JUMPING;
        velY = JUMP_SPEED * skin->jumpMul;
    }
}

void Player::slide() {
    if (!alive) return;
    if (state == PlayerState::RUNNING) {
        state = PlayerState::SLIDING;
        slideTimer = SLIDE_DURATION * skin->slideMul;
    }
}

void Player::kill() {
    alive = false;
    state = PlayerState::DEAD;
    velY = 6.0f; // small death hop for visual feedback
}

void Player::celebrate(float duration) {
    if (!alive) return;
    state = PlayerState::CELEBRATING;
    celebrateTimer = duration;
}

void Player::setInvincible(float duration) {
    invincibleTimer = duration;
}

void Player::update(float dt, float speedFactor) {
    // Smooth horizontal lane transition
    float diff = targetX - x;
    x += diff * std::min(1.0f, LANE_LERP_SPEED * dt);

    if (invincibleTimer > 0.0f) {
        invincibleTimer -= dt;
        blinkPhase += dt * 14.0f;
    }

    if (state == PlayerState::JUMPING) {
        velY -= GRAVITY * dt;
        y += velY * dt;
        if (y <= 0.0f) {
            y = 0.0f;
            velY = 0.0f;
            state = PlayerState::RUNNING;
        }
    } else if (state == PlayerState::SLIDING) {
        slideTimer -= dt;
        if (slideTimer <= 0.0f) state = PlayerState::RUNNING;
    } else if (state == PlayerState::CELEBRATING) {
        celebrateTimer -= dt;
        if (celebrateTimer <= 0.0f) state = PlayerState::RUNNING;
    } else if (state == PlayerState::DEAD) {
        velY -= GRAVITY * dt;
        y += velY * dt;
        if (y < -3.0f) y = -3.0f;
    }

    if (alive) {
        runTime += dt * (1.0f + speedFactor) * skin->speedMul;
        bobOffset = (state == PlayerState::RUNNING) ? std::abs(sinf(runTime * 9.0f)) * 0.12f : 0.0f;
    }
}

AABB Player::getAABB() const {
    AABB box;
    box.minX = x - 0.6f; box.maxX = x + 0.6f;
    box.minZ = z - 0.6f; box.maxZ = z + 0.6f;

    if (state == PlayerState::SLIDING) {
        box.minY = y; box.maxY = y + 0.7f;
    } else {
        box.minY = y + 0.05f; box.maxY = y + 1.9f;
    }
    return box;
}

void Player::drawLimb(float lenY, float thickness, float angle, float r, float g, float b) const {
    glPushMatrix();
    glRotatef(angle, 1, 0, 0);
    glTranslatef(0, -lenY * 0.5f, 0);
    glColor3f(r, g, b);
    glPushMatrix();
    glScalef(thickness, lenY, thickness);
    glutSolidCube(1.0);
    glPopMatrix();
    glPopMatrix();
}

void Player::draw() const {
    // Blink translucent while invincible so the "extra life" window is readable.
    bool hidden = isInvincible() && (sinf(blinkPhase) > 0.4f);
    if (hidden) return;

    glPushMatrix();
    glTranslatef(x, y + bobOffset, z);

    float legSwing = 0.0f, armSwing = 0.0f, crouch = 0.0f, tilt = 0.0f, armsUp = 0.0f, extraBob = 0.0f;
    if (state == PlayerState::RUNNING) {
        legSwing = sinf(runTime * 12.0f) * 45.0f;
        armSwing = -legSwing * 0.8f;
    } else if (state == PlayerState::JUMPING) {
        legSwing = -20.0f; armSwing = 25.0f;
        tilt = -10.0f;
    } else if (state == PlayerState::SLIDING) {
        crouch = 0.85f; tilt = 70.0f;
    } else if (state == PlayerState::DEAD) {
        tilt = 90.0f;
    } else if (state == PlayerState::CELEBRATING) {
        armsUp = 1.0f;
        extraBob = std::abs(sinf(celebrateTimer * 18.0f)) * 0.15f;
    }

    glRotatef(tilt, 1, 0, 0);
    glTranslatef(0, 0.95f - crouch * 0.55f + extraBob, 0);

    // Torso (jersey color from the selected character)
    glColor3f(skin->jerseyR, skin->jerseyG, skin->jerseyB);
    glPushMatrix();
    glScalef(0.62f, (1.0f - crouch * 0.4f) * 0.9f, 0.4f);
    glutSolidCube(1.0);
    glPopMatrix();

    // Shorts
    glColor3f(skin->shortsR, skin->shortsG, skin->shortsB);
    glPushMatrix();
    glTranslatef(0, -0.42f - crouch * 0.1f, 0);
    glScalef(0.58f, 0.3f, 0.42f);
    glutSolidCube(1.0);
    glPopMatrix();

    // Head
    glPushMatrix();
    glTranslatef(0, 0.75f - crouch * 0.3f, 0.05f);
    glColor3f(skin->skinR, skin->skinG, skin->skinB);
    glutSolidSphere(0.28, 14, 14);
    // Hair
    glColor3f(skin->hairR, skin->hairG, skin->hairB);
    glPushMatrix();
    glTranslatef(0, 0.14f, -0.02f);
    glScalef(1.0f, 0.55f, 1.0f);
    glutSolidSphere(0.27, 12, 8);
    glPopMatrix();
    glPopMatrix();

    // Arms (raised overhead during the celebration pose)
    float armAngle = armSwing - armsUp * 150.0f;
    glPushMatrix();
    glTranslatef(-0.42f, 0.32f, 0);
    drawLimb(0.7f, 0.18f, armAngle, skin->skinR, skin->skinG, skin->skinB);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(0.42f, 0.32f, 0);
    drawLimb(0.7f, 0.18f, -armSwing - armsUp * 150.0f, skin->skinR, skin->skinG, skin->skinB);
    glPopMatrix();

    // Legs
    glPushMatrix();
    glTranslatef(-0.2f, -0.45f, 0);
    drawLimb(0.75f, 0.22f, legSwing, 0.15f, 0.15f, 0.55f);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(0.2f, -0.45f, 0);
    drawLimb(0.75f, 0.22f, -legSwing, 0.15f, 0.15f, 0.55f);
    glPopMatrix();

    glPopMatrix();

    // Ground contact shadow
    glPushMatrix();
    glTranslatef(x, 0.02f, z);
    glColor4f(0, 0, 0, 0.35f);
    glRotatef(-90, 1, 0, 0);
    glutSolidTorus(0.02, 0.5, 8, 16);
    glPopMatrix();
}
