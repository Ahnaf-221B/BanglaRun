#pragma once
#include "Player.h"
#include "Track.h"
#include "Particle.h"
#include "Leaderboard.h"
#include "Character.h"
#include <string>

enum class GameState { MENU, CHARACTER_SELECT, PLAYING, PAUSED, GAMEOVER, ENTER_NAME };

class Game {
public:
    Game();
    void init();
    void update(float dt);
    void render(int windowWidth, int windowHeight);

    void onKeyDown(unsigned char key);
    void onKeyUp(unsigned char key);
    void onSpecialKeyDown(int key);
    void onReshape(int w, int h);

    static Game& instance();

private:
    Player player;
    Track track;
    ParticleSystem particles;
    Leaderboard leaderboard;

    GameState state;
    float score;
    int coinsCollected;
    float distance;
    float speed;
    float baseSpeed;
    float maxSpeed;
    float elapsed;
    float shakeTimer;
    float shakeMag;
    float dustTimer;

    int selectedCharacter;
    int lives;
    static constexpr int MAX_LIVES = 2;
    float livesRegenTimer;
    static constexpr float LIVES_REGEN_SECONDS = 30.0f;
    int nextMilestone;
    static constexpr float MILESTONE_STEP = 1500.0f;

    std::string nameInput;

    int winW, winH;

    void resetGame();
    void checkCollisions();
    void loseLife();
    void setupCamera() const;
    void drawHUD() const;
    void drawMenu() const;
    void drawCharacterSelect() const;
    void drawGameOver() const;
    void drawEnterName() const;
    void drawLeaderboardList(float x, float y, float lineH) const;
    void drawSkybox() const;
    void drawText(float x, float y, void* font, const std::string& text) const;
    void drawTextCentered(float y, void* font, const std::string& text) const;
};
