#include "camera.h"
#include "player.h"
#include "sky.h"
#include "textures.h"
#include "environment.h"
#include "flag.h"
#include <GL/freeglut.h>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
constexpr float kPi = 3.14159265f;
constexpr float kDegToRad = kPi / 180.0f;
constexpr float kRadToDeg = 180.0f / kPi;

// Window size for HUD projection
int winW = 800;
int winH = 600;

// Continuous input states
bool keyState[256] = {};
bool arrowUp = false;
bool arrowDown = false;
bool arrowLeft = false;
bool arrowRight = false;
bool shiftLeftHeld = false;
bool shiftRightHeld = false;
bool isLeftMouseDragging = false;
bool jumpQueued = false;
bool showHUD = false;
bool showHelpHUD = false;

// Free-fly orbit pan state (press F to toggle clockwise pan)
bool isPanning = false;
float orbitAngle = 0.0f;
float orbitCenterX = 0.0f, orbitCenterY = 3.5f, orbitCenterZ = 18.0f;
float orbitRadius = 54.0f;
float orbitHeight = 13.0f;

void updateDirectionFromAngles() {
    pitch = std::max(-85.0f, std::min(85.0f, pitch));

    float yawRad = yaw * kDegToRad;
    float pitchRad = pitch * kDegToRad;
    dirX = std::cos(yawRad) * std::cos(pitchRad);
    dirY = std::sin(pitchRad);
    dirZ = std::sin(yawRad) * std::cos(pitchRad);
}

void syncCameraPositionFromPlayer() {
    if (cameraMode == CAM_FIRST_PERSON) {
        camX = getPlayerX();
        camY = getPlayerEyeY();
        camZ = getPlayerZ();
    }
}

void updateOrbitCamera(float dt) {
    orbitAngle += 21.0f * dt;
    if (orbitAngle >= 360.0f) orbitAngle -= 360.0f;

    float rad = orbitAngle * kDegToRad;
    camX = orbitCenterX - orbitRadius * std::sin(rad);
    camY = orbitHeight;
    camZ = orbitCenterZ + orbitRadius * std::cos(rad);

    float toX = orbitCenterX - camX;
    float toY = orbitCenterY - camY;
    float toZ = orbitCenterZ - camZ;
    float len = std::sqrt(toX * toX + toY * toY + toZ * toZ);
    if (len > 0.0001f) {
        dirX = toX / len;
        dirY = toY / len;
        dirZ = toZ / len;
    }

    pitch = std::asin(std::max(-1.0f, std::min(1.0f, dirY))) * kRadToDeg;
    yaw = std::atan2(dirZ, dirX) * kRadToDeg;
}

void setCameraMode(CameraMode nextMode) {
    if (cameraMode == nextMode) return;
    cameraMode = nextMode;
    if (cameraMode != CAM_FREE_FLY) {
        isPanning = false;
    }
    updateDirectionFromAngles();
    syncCameraPositionFromPlayer();
    updateWindowTitle();
}

void resetCameraAndPlayer() {
    resetPlayer();
    resetSkyTime();
    isPanning = false;
    orbitAngle = 0.0f;

    if (cameraMode == CAM_FREE_FLY) {
        camX = 0.0f;
        camY = 10.0f;
        camZ = 72.0f;
        yaw = -90.0f;
        pitch = -9.0f;
        updateDirectionFromAngles();
    } else {
        yaw = -93.0f;
        pitch = 6.0f;
        updateDirectionFromAngles();
        syncCameraPositionFromPlayer();
    }
    updateWindowTitle();
}

void drawBitmapText(float x, float y, void* font, const char* text) {
    glRasterPos2f(x, y);
    glutBitmapString(font, reinterpret_cast<const unsigned char*>(text));
}
} // namespace

CameraMode cameraMode = CAM_FIRST_PERSON;
float camX = 2.6f, camY = 0.81f, camZ = 52.8f;
float yaw = -93.0f, pitch = 6.0f;
float dirX = -0.052f, dirY = 0.105f, dirZ = -0.993f;
int lastX = 400, lastY = 300;

void updateWindowTitle() {
    const char* modeLabel = "1st-Person Walk";
    if (cameraMode == CAM_FREE_FLY) {
        modeLabel = isPanning ? "Free-Fly (Orbit Pan)" : "Free-Fly";
    }

    char title[128];
    std::snprintf(title, sizeof(title), "Jatiyo Sriti Shoudho - %s [I: HUD]", modeLabel);
    glutSetWindowTitle(title);
}

void applyCamera() {
    gluLookAt(camX, camY, camZ,
              camX + dirX, camY + dirY, camZ + dirZ,
              0.0f, 1.0f, 0.0f);
}

void updateCameraAndPlayer(float dt) {
    updateSky(dt, keyState['o'], keyState['p']);
    bool sprinting = shiftLeftHeld || shiftRightHeld;

    // Arrow keys rotate viewing angle smoothly like mouse drag
    bool anyArrow = arrowLeft || arrowRight || arrowUp || arrowDown;
    if (anyArrow) {
        isPanning = false;
        const float yawRate = 95.0f;
        const float pitchRate = 70.0f;
        if (arrowLeft)  yaw -= yawRate * dt;
        if (arrowRight) yaw += yawRate * dt;
        if (arrowUp)    pitch += pitchRate * dt;
        if (arrowDown)  pitch -= pitchRate * dt;
        updateDirectionFromAngles();
    }

    float moveForward = (keyState['w'] ? 1.0f : 0.0f) - (keyState['s'] ? 1.0f : 0.0f);
    float moveRight   = (keyState['d'] ? 1.0f : 0.0f) - (keyState['a'] ? 1.0f : 0.0f);

    if (cameraMode == CAM_FREE_FLY) {
        bool anyFreeMove = (moveForward != 0.0f) || (moveRight != 0.0f) ||
                           keyState['e'] || keyState['q'] || keyState[' '];

        if (isPanning && !anyFreeMove && !anyArrow) {
            updateOrbitCamera(dt);
        } else {
            if (anyFreeMove && isPanning) {
                isPanning = false;
                updateWindowTitle();
            }

            float yawRad = yaw * kDegToRad;
            float rightX = -std::sin(yawRad);
            float rightZ = std::cos(yawRad);

            float vx = dirX * moveForward + rightX * moveRight;
            float vy = dirY * moveForward;
            float vz = dirZ * moveForward + rightZ * moveRight;

            if (keyState['e'] || keyState[' ']) vy += 1.0f;
            if (keyState['q']) vy -= 1.0f;

            float vLen = std::sqrt(vx * vx + vy * vy + vz * vz);
            if (vLen > 0.01f) {
                float flySpeed = sprinting ? 26.0f : 12.0f;
                camX += (vx / vLen) * flySpeed * dt;
                camY += (vy / vLen) * flySpeed * dt;
                camZ += (vz / vLen) * flySpeed * dt;
            }
        }
        jumpQueued = false;
    } else {
        // Disembodied 1st-person exploration
        bool doJump = jumpQueued;
        jumpQueued = false;

        updatePlayer(dt, moveForward, moveRight, yaw, sprinting, doJump);
        syncCameraPositionFromPlayer();
    }
}

void keyboardDown(unsigned char key, int x, int y) {
    (void)x;
    (void)y;

    if (key == 27) {
        std::exit(0);
    }

    unsigned char k = static_cast<unsigned char>(std::tolower(key));
    keyState[k] = true;

    if (k == ' ') {
        jumpQueued = true;
    } else if (k == 'v') {
        CameraMode next = (cameraMode == CAM_FIRST_PERSON) ? CAM_FREE_FLY : CAM_FIRST_PERSON;
        setCameraMode(next);
    } else if (k == '1') {
        setCameraMode(CAM_FIRST_PERSON);
    } else if (k == '2') {
        setCameraMode(CAM_FREE_FLY);
    } else if (k == 'f') {
        if (cameraMode != CAM_FREE_FLY) {
            setCameraMode(CAM_FREE_FLY);
            isPanning = true;
            orbitAngle = 0.0f;
            updateOrbitCamera(0.0f);
        } else {
            isPanning = !isPanning;
            if (isPanning) {
                orbitAngle = 0.0f;
                updateOrbitCamera(0.0f);
            }
        }
        updateWindowTitle();
    } else if (k == 'l') {
        toggleAutoSkyCycle();
        updateWindowTitle();
    } else if (k == '-' || k == '_') {
        toggleTextures();
    } else if (k == '=' || k == '+') {
        toggleDetails();
    } else if (k == '0' || k == ')') {
        toggleWreaths();
    } else if (key == '?') {
        nextSecretFlag();
    } else if (k == 'r') {
        resetCameraAndPlayer();
    } else if (k == 'i') {
        showHUD = !showHUD;
    } else if (k == 'h') {
        showHelpHUD = !showHelpHUD;
        if (showHelpHUD) {
            showHUD = true;
        }
    }
}

void keyboardUp(unsigned char key, int x, int y) {
    (void)x;
    (void)y;
    unsigned char k = static_cast<unsigned char>(std::tolower(key));
    keyState[k] = false;
}

void specialKeyDown(int key, int x, int y) {
    (void)x;
    (void)y;
    if (key == GLUT_KEY_UP) arrowUp = true;
    if (key == GLUT_KEY_DOWN) arrowDown = true;
    if (key == GLUT_KEY_LEFT) arrowLeft = true;
    if (key == GLUT_KEY_RIGHT) arrowRight = true;
    if (key == GLUT_KEY_SHIFT_L) shiftLeftHeld = true;
    if (key == GLUT_KEY_SHIFT_R) shiftRightHeld = true;
}

void specialKeyUp(int key, int x, int y) {
    (void)x;
    (void)y;
    if (key == GLUT_KEY_UP) arrowUp = false;
    if (key == GLUT_KEY_DOWN) arrowDown = false;
    if (key == GLUT_KEY_LEFT) arrowLeft = false;
    if (key == GLUT_KEY_RIGHT) arrowRight = false;
    if (key == GLUT_KEY_SHIFT_L) shiftLeftHeld = false;
    if (key == GLUT_KEY_SHIFT_R) shiftRightHeld = false;
}

void mouseMotion(int x, int y) {
    if (!isLeftMouseDragging) {
        lastX = x;
        lastY = y;
        return;
    }

    isPanning = false;
    yaw   += (x - lastX) * 0.22f;
    pitch += (lastY - y) * 0.22f;
    lastX = x;
    lastY = y;

    updateDirectionFromAngles();
    syncCameraPositionFromPlayer();
}

void mouseClick(int button, int state, int x, int y) {
    lastX = x;
    lastY = y;
    if (button == GLUT_LEFT_BUTTON) {
        isLeftMouseDragging = (state == GLUT_DOWN);
    }
}

void reshape(int w, int h) {
    if (h == 0) h = 1;
    winW = w;
    winH = h;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, static_cast<double>(w) / static_cast<double>(h), 0.08, 260.0);
    glMatrixMode(GL_MODELVIEW);
}

void drawHUD() {
    if (!showHUD) return;

    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_STENCIL_TEST);
    glEnable(GL_BLEND);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0.0, static_cast<double>(winW), 0.0, static_cast<double>(winH));

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    const char* modeText = "MODE: 1st-Person Walk";
    if (cameraMode == CAM_FREE_FLY) {
        modeText = isPanning ? "MODE: Free-Fly (Orbit Pan)" : "MODE: Free-Fly Drone";
    }

    char timeBuf[64];
    formatTimeOfDay(timeBuf, sizeof(timeBuf));
    char timeLine[80];
    std::snprintf(timeLine, sizeof(timeLine), "TIME: %s", timeBuf);

    char toggleLine[110];
    std::snprintf(toggleLine, sizeof(toggleLine), "Tex [-]: %s | Details [=]: %s | Wreaths [0]: %s",
                  areTexturesEnabled() ? "ON" : "OFF",
                  areDetailsEnabled() ? "ON" : "OFF",
                  areWreathsEnabled() ? "ON" : "OFF");

    float boxW = showHelpHUD ? 545.0f : 520.0f;
    float boxH = showHelpHUD ? 276.0f : 88.0f;
    float padX = 12.0f;
    float topY = static_cast<float>(winH) - 12.0f;

    glColor4f(0.06f, 0.09f, 0.12f, 0.65f);
    glBegin(GL_QUADS);
        glVertex2f(padX, topY - boxH);
        glVertex2f(padX + boxW, topY - boxH);
        glVertex2f(padX + boxW, topY);
        glVertex2f(padX, topY);
    glEnd();

    glColor3f(0.96f, 0.84f, 0.32f);
    drawBitmapText(padX + 10.0f, topY - 20.0f, GLUT_BITMAP_HELVETICA_18, modeText);

    glColor3f(0.68f, 0.88f, 1.00f);
    drawBitmapText(padX + 10.0f, topY - 38.0f, GLUT_BITMAP_9_BY_15, timeLine);

    glColor3f(0.76f, 0.96f, 0.78f);
    drawBitmapText(padX + 10.0f, topY - 56.0f, GLUT_BITMAP_9_BY_15, toggleLine);

    glColor3f(0.92f, 0.94f, 0.96f);
    if (!showHelpHUD) {
        drawBitmapText(padX + 10.0f, topY - 74.0f, GLUT_BITMAP_9_BY_15,
                       "[V] Mode | [O/P] Time | [-/=/0] Tex/Details/Wreaths | [H] Help");
    } else {
        drawBitmapText(padX + 10.0f, topY - 82.0f, GLUT_BITMAP_9_BY_15,
                       "V / 1,2   : Toggle 1st-Person Walk / Free-Fly");
        drawBitmapText(padX + 10.0f, topY - 102.0f, GLUT_BITMAP_9_BY_15,
                       "W A S D   : Walk (1st-Person) / Move (Free-Fly)");
        drawBitmapText(padX + 10.0f, topY - 122.0f, GLUT_BITMAP_9_BY_15,
                       "Shift     : Sprint / Fast Fly");
        drawBitmapText(padX + 10.0f, topY - 142.0f, GLUT_BITMAP_9_BY_15,
                       "Space     : Jump (Walk) / Fly Up (Free-Fly)");
        drawBitmapText(padX + 10.0f, topY - 162.0f, GLUT_BITMAP_9_BY_15,
                       "Arrows / Left-Drag : Look Around");
        drawBitmapText(padX + 10.0f, topY - 182.0f, GLUT_BITMAP_9_BY_15,
                       "E / Q     : Fly Up / Down (Free-Fly)");
        drawBitmapText(padX + 10.0f, topY - 202.0f, GLUT_BITMAP_9_BY_15,
                       "O / P     : Move Time Backwards / Forwards   (L: Auto)");
        drawBitmapText(padX + 10.0f, topY - 222.0f, GLUT_BITMAP_9_BY_15,
                       "- / = / 0 : Textures / Details / Bengali Flower Wreaths");
        drawBitmapText(padX + 10.0f, topY - 242.0f, GLUT_BITMAP_9_BY_15,
                       "F: Orbit  R: Reset  I: Hide HUD  H: Hide Help  Esc: Quit");
    }

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);

    glPopAttrib();
}
