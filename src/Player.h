#pragma once
#include "Vec3.h"
#include "Character.h"

enum class PlayerState { RUNNING, JUMPING, SLIDING, DEAD, CELEBRATING };

class Player {
public:
    Player();
    void reset();
    void setSkin(const CharacterSkin& skin);
    void update(float dt, float speedFactor);
    void draw() const;

    void moveLeft();
    void moveRight();
    void jump();
    void slide();
    void kill();
    void celebrate(float duration); // brief signature pose on milestones/high score

    void setInvincible(float duration);
    bool isInvincible() const { return invincibleTimer > 0.0f; }

    AABB getAABB() const;

    float x, y, z;          // world position (z is fixed at 0; world scrolls instead)
    int lane;                // -1, 0, 1
    PlayerState state;
    bool alive;

private:
    const CharacterSkin* skin;
    float targetX;
    float velY;
    float slideTimer;
    float runTime;
    float leanZ;             // forward lean for visual flair
    float bobOffset;
    float invincibleTimer;
    float blinkPhase;
    float celebrateTimer;

    static constexpr float LANE_WIDTH = 2.4f;
    static constexpr float GRAVITY = 28.0f;
    static constexpr float JUMP_SPEED = 11.0f;
    static constexpr float SLIDE_DURATION = 0.7f;
    static constexpr float LANE_LERP_SPEED = 10.0f;

    void drawLimb(float lenY, float thickness, float angle, float r, float g, float b) const;
};
