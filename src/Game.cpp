#include "Game.h"
#include "SoundManager.h"
#include "Texture.h"
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif
#include <cstdio>
#include <sstream>
#include <iomanip>
#include <algorithm>

Game& Game::instance() {
    static Game g;
    return g;
}

Game::Game()
    : leaderboard("leaderboard.txt"),
      state(GameState::MENU),
      score(0), coinsCollected(0), distance(0),
      speed(9.0f), baseSpeed(6.0f), maxSpeed(16.0f), elapsed(0),
      shakeTimer(0), shakeMag(0), dustTimer(0),
      selectedCharacter(0), lives(MAX_LIVES), livesRegenTimer(0), nextMilestone((int)MILESTONE_STEP),
      winW(1024), winH(768) {}

void Game::init() {
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_NORMALIZE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glShadeModel(GL_SMOOTH);

    GLfloat lightPos[] = { -6.0f, 15.0f, 8.0f, 1.0f };
    GLfloat lightAmb[] = { 0.35f, 0.35f, 0.4f, 1.0f };
    GLfloat lightDif[] = { 0.9f, 0.88f, 0.8f, 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
    glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmb);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDif);

    // Distance fog adds real depth to the fixed-function pipeline for free.
    glEnable(GL_FOG);
    GLfloat fogColor[] = { 0.75f, 0.82f, 0.92f, 1.0f };
    glFogfv(GL_FOG_COLOR, fogColor);
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogf(GL_FOG_START, 25.0f);
    glFogf(GL_FOG_END, 70.0f);

    glClearColor(0.75f, 0.82f, 0.92f, 1.0f);

    Textures::init();
    SoundManager::init();
    resetGame();
}

void Game::resetGame() {
    player.reset();
    player.setSkin(CharacterRoster::get(selectedCharacter));
    track.reset();
    particles.clear();
    score = 0;
    coinsCollected = 0;
    distance = 0;
    speed = baseSpeed;
    elapsed = 0;
    shakeTimer = 0;
    dustTimer = 0;
    lives = MAX_LIVES;
    livesRegenTimer = 0;
    nextMilestone = (int)MILESTONE_STEP;
    nameInput.clear();
}

void Game::onKeyDown(unsigned char key) {
    if (state == GameState::ENTER_NAME) {
        if (key == 13 || key == 10) { // Enter
            if (nameInput.empty()) nameInput = "YOU";
            leaderboard.addScore(nameInput, (int)score);
            state = GameState::GAMEOVER;
        } else if (key == 8 || key == 127) { // Backspace
            if (!nameInput.empty()) nameInput.pop_back();
        } else if (nameInput.size() < 10 && key >= 32 && key < 127) {
            nameInput.push_back((char)toupper(key));
        }
        return;
    }

    if (state == GameState::CHARACTER_SELECT) {
        switch (key) {
            case 'a': case 'A':
                selectedCharacter = (selectedCharacter - 1 + CharacterRoster::count()) % CharacterRoster::count();
                SoundManager::playSelect();
                break;
            case 'd': case 'D':
                selectedCharacter = (selectedCharacter + 1) % CharacterRoster::count();
                SoundManager::playSelect();
                break;
            case ' ': case 13: case 10:
                resetGame();
                state = GameState::PLAYING;
                break;
            case 27:
                state = GameState::MENU;
                break;
            default: break;
        }
        return;
    }

    switch (key) {
        case ' ':
        case 'w': case 'W':
            if (state == GameState::MENU) { state = GameState::CHARACTER_SELECT; }
            else if (state == GameState::PLAYING) { player.jump(); SoundManager::playJump(); }
            else if (state == GameState::GAMEOVER) { state = GameState::CHARACTER_SELECT; }
            break;
        case 's': case 'S':
            if (state == GameState::PLAYING) { player.slide(); SoundManager::playSlide(); }
            break;
        case 'a': case 'A':
            if (state == GameState::PLAYING) player.moveLeft();
            break;
        case 'd': case 'D':
            if (state == GameState::PLAYING) player.moveRight();
            break;
        case 'p': case 'P':
            if (state == GameState::PLAYING) state = GameState::PAUSED;
            else if (state == GameState::PAUSED) state = GameState::PLAYING;
            break;
        case 'm': case 'M':
            SoundManager::setEnabled(!SoundManager::isEnabled());
            break;
        case 27: // ESC
#ifdef __EMSCRIPTEN__
            // A web page can't quit itself; ESC pauses instead.
            if (state == GameState::PLAYING) state = GameState::PAUSED;
#else
            exit(0);
#endif
            break;
        default: break;
    }
}

void Game::onKeyUp(unsigned char) {}

void Game::onSpecialKeyDown(int key) {
#ifdef __EMSCRIPTEN__
    // Emscripten's GLUT reports Backspace/Delete as special keys (120/111)
    // rather than ASCII 8/127, so handle them here for name entry.
    if (state == GameState::ENTER_NAME) {
        if ((key == 120 || key == 111) && !nameInput.empty()) nameInput.pop_back();
        return;
    }
#endif
    if (state == GameState::CHARACTER_SELECT) {
        if (key == GLUT_KEY_LEFT) { selectedCharacter = (selectedCharacter - 1 + CharacterRoster::count()) % CharacterRoster::count(); SoundManager::playSelect(); }
        else if (key == GLUT_KEY_RIGHT) { selectedCharacter = (selectedCharacter + 1) % CharacterRoster::count(); SoundManager::playSelect(); }
        return;
    }
    if (state != GameState::PLAYING) return;
    switch (key) {
        case GLUT_KEY_LEFT:  player.moveLeft(); break;
        case GLUT_KEY_RIGHT: player.moveRight(); break;
        case GLUT_KEY_UP:    player.jump(); SoundManager::playJump(); break;
        case GLUT_KEY_DOWN:  player.slide(); SoundManager::playSlide(); break;
        default: break;
    }
}

void Game::onReshape(int w, int h) {
    winW = w; winH = std::max(h, 1);
    glViewport(0, 0, w, winH);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0, (double)w / (double)winH, 0.1, 200.0);
    glMatrixMode(GL_MODELVIEW);
}

void Game::loseLife() {
    lives--;
    livesRegenTimer = 0.0f;
    SoundManager::playLifeLost();
    particles.emitBurst(Vec3(player.x, player.y + 1.0f, player.z), 18, 0.9f, 0.3f, 0.1f, 4.0f);
    shakeTimer = 0.3f;
    shakeMag = 0.25f;

    if (lives <= 0) {
        player.kill();
        SoundManager::playCrash();
        shakeTimer = 0.4f;
        shakeMag = 0.35f;
    } else {
        // A short "stumble" invincibility window so the same obstacle can't
        // instantly chain-kill the player, and it doubles as the visible
        // grace period leading into the 30s life-regen countdown.
        player.setInvincible(1.6f);
    }
}

void Game::checkCollisions() {
    AABB pBox = player.getAABB();

    for (auto& o : track.obstacles) {
        if (o.passed) continue;
        if (o.z < -1.0f || o.z > 1.0f) continue; // only check near player
        if (!o.isDangerousNow()) continue;        // e.g. spike trap currently retracted
        AABB oBox = o.getAABB();
        if (pBox.intersects(oBox)) {
            o.passed = true;
            if (player.isInvincible()) continue;
            loseLife();
        }
    }

    for (auto& c : track.coins) {
        if (c.collected) continue;
        if (c.z < -1.0f || c.z > 1.0f) continue;
        AABB cBox = c.getAABB();
        if (pBox.intersects(cBox)) {
            c.collected = true;
            coinsCollected++;
            score += 50;
            SoundManager::playCoin();
            particles.emitBurst(Vec3(c.x, c.y, c.z), 12, 1.0f, 0.85f, 0.1f, 2.5f);
        }
    }
}

void Game::update(float dt) {
    if (state != GameState::PLAYING) {
        // still let dead-player animation / particles settle during transition
        particles.update(dt);
        return;
    }

    elapsed += dt;
    distance += speed * dt;
    // Starts slow and ramps up with distance, hard-capped at maxSpeed.
    speed = std::min(baseSpeed + distance * 0.012f, maxSpeed);
    score += speed * dt * 1.2f;

    if ((int)score >= nextMilestone && player.state == PlayerState::RUNNING) {
        player.celebrate(0.9f);
        SoundManager::playCelebration(CharacterRoster::get(selectedCharacter).callout);
        particles.emitBurst(Vec3(player.x, player.y + 1.6f, player.z), 26, 1.0f, 0.9f, 0.2f, 4.5f);
        nextMilestone += (int)MILESTONE_STEP;
    }

    player.update(dt, (speed - baseSpeed) / baseSpeed);

    if (player.alive) {
        track.update(dt, speed);
        checkCollisions();

        dustTimer -= dt;
        if (dustTimer <= 0.0f && player.state == PlayerState::RUNNING) {
            particles.emitDust(Vec3(player.x, 0.05f, player.z + 0.3f));
            dustTimer = 0.06f;
        }

        // Refill a lost life after surviving LIVES_REGEN_SECONDS unharmed.
        if (lives < MAX_LIVES) {
            livesRegenTimer += dt;
            if (livesRegenTimer >= LIVES_REGEN_SECONDS) {
                lives++;
                livesRegenTimer = 0.0f;
                SoundManager::playLifeRegen();
                particles.emitBurst(Vec3(player.x, player.y + 1.2f, player.z), 20, 0.3f, 1.0f, 0.4f, 4.0f);
            }
        }
    } else {
        player.update(dt, 0);
        shakeTimer -= dt;
        // wait for the death hop to settle, then move to name-entry / gameover
        if (player.y <= -2.9f) {
            if (leaderboard.qualifies((int)score)) state = GameState::ENTER_NAME;
            else state = GameState::GAMEOVER;
        }
    }

    particles.update(dt);
    if (shakeTimer > 0) shakeTimer -= dt;
}

void Game::setupCamera() const {
    float shakeX = 0, shakeY = 0;
    if (shakeTimer > 0) {
        shakeX = ((rand() % 200) / 100.0f - 1.0f) * shakeMag;
        shakeY = ((rand() % 200) / 100.0f - 1.0f) * shakeMag;
    }

    float camX = player.x * 0.5f + shakeX;
    float camY = 4.2f + player.y * 0.3f + shakeY;
    float camZ = 7.5f;

    gluLookAt(camX, camY, camZ,
              player.x * 0.5f, 1.6f, -4.0f,
              0.0, 1.0, 0.0);
}

void Game::drawSkybox() const {
    // Gradient + soft cloud band backdrop using the procedurally generated
    // sky texture instead of a flat two-color quad.
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_FOG);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, Textures::sky());
    glColor3f(1, 1, 1);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0); glVertex3f(-100, 40, -90);
    glTexCoord2f(1, 0); glVertex3f(100, 40, -90);
    glTexCoord2f(1, 1); glVertex3f(100, -5, -90);
    glTexCoord2f(0, 1); glVertex3f(-100, -5, -90);
    glEnd();
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_FOG);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

void Game::drawText(float x, float y, void* font, const std::string& text) const {
    glRasterPos2f(x, y);
    for (char c : text) glutBitmapCharacter(font, c);
}

void Game::drawTextCentered(float y, void* font, const std::string& text) const {
    int width = 0;
    for (char c : text) width += glutBitmapWidth(font, c);
    drawText((winW - width) / 2.0f, y, font, text);
}

void Game::drawHUD() const {
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, winW, 0, winH);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_FOG);

    std::ostringstream ss;
    ss << "SCORE: " << (int)score;
    glColor3f(1, 1, 1);
    drawText(20, winH - 35, GLUT_BITMAP_HELVETICA_18, ss.str());

    std::ostringstream cs;
    cs << "COINS: " << coinsCollected;
    drawText(20, winH - 60, GLUT_BITMAP_HELVETICA_18, cs.str());

    std::ostringstream sp;
    sp << "SPEED: " << std::fixed << std::setprecision(1) << speed << " / " << maxSpeed;
    drawText(20, winH - 85, GLUT_BITMAP_HELVETICA_18, sp.str());

    // Lives, drawn as simple hearts (filled = alive life, hollow = lost).
    for (int i = 0; i < MAX_LIVES; ++i) {
        if (i < lives) glColor3f(1.0f, 0.25f, 0.35f);
        else glColor3f(0.4f, 0.4f, 0.4f);
        drawText(20 + i * 26, winH - 110, GLUT_BITMAP_HELVETICA_18, "<3");
    }
    if (lives < MAX_LIVES) {
        std::ostringstream rs;
        rs << "next life in " << std::max(0, (int)(LIVES_REGEN_SECONDS - livesRegenTimer)) << "s";
        glColor3f(0.85f, 0.85f, 0.85f);
        drawText(80, winH - 110, GLUT_BITMAP_HELVETICA_12, rs.str());
    }

    if (state == GameState::PAUSED) {
        glColor3f(1, 1, 0.2f);
        drawTextCentered(winH / 2.0f, GLUT_BITMAP_HELVETICA_18, "PAUSED - press P to resume");
    }

    glColor3f(0.9f, 0.9f, 0.9f);
    {
        // right-align the hint so it never runs off the edge of the window
        const std::string hint = "A/D or arrows: lane  |  W/Up: jump  |  S/Down: slide  |  M: mute";
        int hintW = 0;
        for (char ch : hint) hintW += glutBitmapWidth(GLUT_BITMAP_HELVETICA_12, ch);
        drawText((float)(winW - hintW - 20), 20, GLUT_BITMAP_HELVETICA_12, hint);
    }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_FOG);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

void Game::drawLeaderboardList(float x, float y, float lineH) const {
    int rank = 1;
    for (const auto& e : leaderboard.entries()) {
        std::ostringstream ss;
        ss << rank << ". " << e.name << " - " << e.score;
        drawText(x, y - (rank - 1) * lineH, GLUT_BITMAP_HELVETICA_18, ss.str());
        rank++;
        if (rank > 5) break;
    }
}

void Game::drawMenu() const {
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, winW, 0, winH);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_FOG);

    glColor3f(1.0f, 0.85f, 0.2f);
    drawTextCentered(winH - 120, GLUT_BITMAP_TIMES_ROMAN_24, "TEMPLE DASH 3D");

    glColor3f(1, 1, 1);
    drawTextCentered(winH - 170, GLUT_BITMAP_HELVETICA_18, "Press SPACE or W to choose your runner");
    drawTextCentered(winH - 200, GLUT_BITMAP_HELVETICA_18,
                      "A/D: change lane   W/Up: jump   S/Down: slide   P: pause   M: mute");

    glColor3f(0.9f, 0.9f, 0.4f);
    drawTextCentered(winH - 260, GLUT_BITMAP_HELVETICA_18, "-- TOP SCORES --");
    glColor3f(1, 1, 1);
    drawLeaderboardList(winW / 2.0f - 90, winH - 300, 28);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_FOG);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

void Game::drawCharacterSelect() const {
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, winW, 0, winH);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_FOG);

    glColor4f(0, 0, 0, 0.55f);
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(winW, 0);
    glVertex2f(winW, winH); glVertex2f(0, winH);
    glEnd();

    glColor3f(1.0f, 0.85f, 0.2f);
    drawTextCentered(winH - 100, GLUT_BITMAP_TIMES_ROMAN_24, "CHOOSE YOUR RUNNER");

    int n = CharacterRoster::count();
    float slotW = winW / (float)(n + 1);
    for (int i = 0; i < n; ++i) {
        const CharacterSkin& c = CharacterRoster::get(i);
        float cx = slotW * (i + 1);
        bool sel = (i == selectedCharacter);

        if (sel) {
            glColor4f(1.0f, 0.85f, 0.2f, 0.25f);
            glBegin(GL_QUADS);
            glVertex2f(cx - 90, winH - 500);
            glVertex2f(cx + 90, winH - 500);
            glVertex2f(cx + 90, winH - 220);
            glVertex2f(cx - 90, winH - 220);
            glEnd();
        }

        // Jersey swatch
        glColor3f(c.jerseyR, c.jerseyG, c.jerseyB);
        glBegin(GL_QUADS);
        glVertex2f(cx - 40, winH - 300);
        glVertex2f(cx + 40, winH - 300);
        glVertex2f(cx + 40, winH - 380);
        glVertex2f(cx - 40, winH - 380);
        glEnd();

        glColor3f(sel ? 1.0f : 0.85f, sel ? 0.9f : 0.85f, sel ? 0.3f : 0.85f);
        std::ostringstream num; num << "#" << c.number;
        int nw = 0; for (char ch : num.str()) nw += glutBitmapWidth(GLUT_BITMAP_HELVETICA_18, ch);
        drawText(cx - nw / 2.0f, winH - 345, GLUT_BITMAP_HELVETICA_18, num.str());

        glColor3f(1, 1, 1);
        int nameW = 0; for (char ch : c.name) nameW += glutBitmapWidth(GLUT_BITMAP_HELVETICA_18, ch);
        drawText(cx - nameW / 2.0f, winH - 410, GLUT_BITMAP_HELVETICA_18, c.name);

        int clubW = 0; for (char ch : c.club) clubW += glutBitmapWidth(GLUT_BITMAP_HELVETICA_12, ch);
        glColor3f(0.8f, 0.8f, 0.8f);
        drawText(cx - clubW / 2.0f, winH - 430, GLUT_BITMAP_HELVETICA_12, c.club);

        glColor3f(0.7f, 0.9f, 1.0f);
        int roleW = 0; for (char ch : c.role) roleW += glutBitmapWidth(GLUT_BITMAP_HELVETICA_12, ch);
        drawText(cx - roleW / 2.0f, winH - 450, GLUT_BITMAP_HELVETICA_12, c.role);
    }

    glColor3f(0.9f, 0.9f, 0.9f);
    drawTextCentered(70, GLUT_BITMAP_HELVETICA_18, "A/D or arrows to browse   |   SPACE to confirm");

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_FOG);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

void Game::drawGameOver() const {
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, winW, 0, winH);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_FOG);

    glColor4f(0, 0, 0, 0.55f);
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(winW, 0);
    glVertex2f(winW, winH); glVertex2f(0, winH);
    glEnd();

    glColor3f(1.0f, 0.3f, 0.3f);
    drawTextCentered(winH - 200, GLUT_BITMAP_TIMES_ROMAN_24, "GAME OVER");

    std::ostringstream ss;
    ss << "Final Score: " << (int)score << "   Coins: " << coinsCollected;
    glColor3f(1, 1, 1);
    drawTextCentered(winH - 240, GLUT_BITMAP_HELVETICA_18, ss.str());

    glColor3f(0.9f, 0.9f, 0.4f);
    drawTextCentered(winH - 290, GLUT_BITMAP_HELVETICA_18, "-- TOP SCORES --");
    glColor3f(1, 1, 1);
    drawLeaderboardList(winW / 2.0f - 90, winH - 330, 28);

    glColor3f(0.8f, 1.0f, 0.8f);
    drawTextCentered(90, GLUT_BITMAP_HELVETICA_18, "Press SPACE or W to pick a runner and play again");

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_FOG);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

void Game::drawEnterName() const {
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, winW, 0, winH);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_FOG);

    glColor4f(0, 0, 0, 0.55f);
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(winW, 0);
    glVertex2f(winW, winH); glVertex2f(0, winH);
    glEnd();

    glColor3f(0.3f, 1.0f, 0.4f);
    drawTextCentered(winH - 200, GLUT_BITMAP_TIMES_ROMAN_24, "NEW HIGH SCORE!");

    std::ostringstream ss;
    ss << "Score: " << (int)score;
    glColor3f(1, 1, 1);
    drawTextCentered(winH - 240, GLUT_BITMAP_HELVETICA_18, ss.str());

    drawTextCentered(winH - 280, GLUT_BITMAP_HELVETICA_18, "Enter your initials, then press ENTER:");

    glColor3f(1.0f, 0.85f, 0.2f);
    drawTextCentered(winH - 320, GLUT_BITMAP_TIMES_ROMAN_24, nameInput + "_");

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_FOG);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

void Game::render(int windowWidth, int windowHeight) {
    winW = windowWidth; winH = windowHeight;

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    setupCamera();
    drawSkybox();
    track.draw();
    player.draw();
    particles.draw();

    if (state == GameState::MENU) {
        drawMenu();
    } else if (state == GameState::CHARACTER_SELECT) {
        drawCharacterSelect();
    } else if (state == GameState::PLAYING || state == GameState::PAUSED) {
        drawHUD();
    } else if (state == GameState::GAMEOVER) {
        drawHUD();
        drawGameOver();
    } else if (state == GameState::ENTER_NAME) {
        drawHUD();
        drawEnterName();
    }

    glutSwapBuffers();
}
