// Temple Dash 3D
// A Temple-Run-style endless runner built with C++ / OpenGL (fixed-function) / GLUT.
// Features: lane-based running, physics-based jump & slide, procedurally spawned
// obstacles & coins, particle effects, screen shake, HUD, main menu, and a
// persistent file-based leaderboard.
//
// Controls:
//   A / Left Arrow   - move left
//   D / Right Arrow  - move right
//   W / Up Arrow / Space - jump
//   S / Down Arrow   - slide
//   P                - pause / resume
//   M                - mute / unmute sound
//   ESC              - quit

#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include "Game.h"
#include <ctime>
#include <cstdlib>

static const int WINDOW_W = 1024;
static const int WINDOW_H = 768;
static int lastTimeMs = 0;

void displayCallback() {
    Game::instance().render(glutGet(GLUT_WINDOW_WIDTH), glutGet(GLUT_WINDOW_HEIGHT));
}

void reshapeCallback(int w, int h) {
    Game::instance().onReshape(w, h);
}

void keyboardDownCallback(unsigned char key, int, int) {
    Game::instance().onKeyDown(key);
}

void keyboardUpCallback(unsigned char key, int, int) {
    Game::instance().onKeyUp(key);
}

void specialKeyCallback(int key, int, int) {
    Game::instance().onSpecialKeyDown(key);
}

void timerCallback(int) {
    int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = (now - lastTimeMs) / 1000.0f;
    lastTimeMs = now;
    if (dt > 0.05f) dt = 0.05f; // clamp to avoid huge steps after a stall

    Game::instance().update(dt);
    glutPostRedisplay();

    glutTimerFunc(16, timerCallback, 0); // ~60 FPS
}

int main(int argc, char** argv) {
    srand((unsigned)time(nullptr));

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
    glutInitWindowSize(WINDOW_W, WINDOW_H);
    glutInitWindowPosition(80, 40);
    glutCreateWindow("Temple Dash 3D");

    Game::instance().init();

    glutDisplayFunc(displayCallback);
    glutReshapeFunc(reshapeCallback);
    glutKeyboardFunc(keyboardDownCallback);
    glutKeyboardUpFunc(keyboardUpCallback);
    glutSpecialFunc(specialKeyCallback);

    lastTimeMs = glutGet(GLUT_ELAPSED_TIME);
    glutTimerFunc(16, timerCallback, 0);

    glutMainLoop();
    return 0;
}
