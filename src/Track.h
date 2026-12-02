#pragma once
#include "Obstacle.h"
#include "Coin.h"
#include <vector>

class Track {
public:
    Track();
    void reset();
    void update(float dt, float scrollSpeed);
    void draw() const;

    std::vector<Obstacle> obstacles;
    std::vector<Coin> coins;

private:
    float nextSpawnZ;      // furthest Z generated so far (world scrolls toward camera)
    float tileScrollZ;     // for scrolling ground texture illusion

    static constexpr float SPAWN_AHEAD = -60.0f; // spawn far in front (negative Z)
    static constexpr float DESPAWN_BEHIND = 8.0f; // remove once behind camera
    static constexpr float SEGMENT_LENGTH = 9.0f;

    void generateSegment();
    void drawGround() const;
    void drawSideDecor() const;
    void drawStadium() const;
};
