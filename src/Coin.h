#pragma once
#include "Vec3.h"

class Coin {
public:
    Coin(int lane, float z, float yOffset = 1.0f);
    void update(float dt);
    void draw() const;
    AABB getAABB() const;

    int lane;
    float x, y, z;
    bool collected;

private:
    float spinAngle;
    float bobPhase;
};
