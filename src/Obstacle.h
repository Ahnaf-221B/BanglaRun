#pragma once
#include "Vec3.h"

enum class ObstacleType {
    GROUND_BARRIER,  // must jump over
    OVERHEAD_BAR,    // must slide under
    SIDE_PILLAR,     // blocks a lane, must switch lanes
    ROLLING_BOULDER, // classic chase-style hazard filling a lane, must switch lanes
    SPIKE_TRAP       // ground spikes that rhythmically pop up, must time a jump
};

class Obstacle {
public:
    Obstacle(ObstacleType type, int lane, float z);
    void update(float dt);
    void draw() const;
    AABB getAABB() const;
    bool isDangerousNow() const; // false for SPIKE_TRAP while retracted

    ObstacleType type;
    int lane;
    float x, z;
    bool passed; // already scored/checked, avoid double collision or double score

private:
    float animTime;
};
