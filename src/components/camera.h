#pragma once

enum CameraMode {
    CAM_FIRST_PERSON = 0,
    CAM_FREE_FLY = 1
};

extern CameraMode cameraMode;
extern float camX, camY, camZ;
extern float yaw, pitch;
extern float dirX, dirY, dirZ;
extern int lastX, lastY;

void applyCamera();
void updateCameraAndPlayer(float dt);

void keyboardDown(unsigned char key, int x, int y);
void keyboardUp(unsigned char key, int x, int y);
void specialKeyDown(int key, int x, int y);
void specialKeyUp(int key, int x, int y);

void mouseMotion(int x, int y);
void mouseClick(int button, int state, int x, int y);
void reshape(int w, int h);

void drawHUD();
void updateWindowTitle();
