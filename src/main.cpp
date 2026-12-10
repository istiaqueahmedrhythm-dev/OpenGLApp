#include <GL/freeglut.h>
#include <algorithm>
#include "components/camera.h"
#include "components/player.h"
#include "components/sky.h"
#include "components/monument.h"
#include "components/flag.h"
#include "components/pool.h"
#include "components/ground.h"
#include "components/lawns.h"
#include "components/environment.h"
#include "components/textures.h"

int lastFrameTimeMs = 0;

void timerUpdate(int value) {
    (void)value;
    int nowMs = glutGet(GLUT_ELAPSED_TIME);
    float dt = (nowMs - lastFrameTimeMs) * 0.001f;
    lastFrameTimeMs = nowMs;

    if (dt <= 0.0f) dt = 0.016f;
    dt = std::min(dt, 0.05f);

    updateCameraAndPlayer(dt);
    glutPostRedisplay();
    glutTimerFunc(16, timerUpdate, 0);
}

void display() {
    applySkyLightingAndFog();
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    applyCamera();
    applySkyLightPositions();

    float animTime = getElapsedTime();
    float nightFactor = getNightFactor();

    // 1. Draw the sky dome behind the scene, then the normal opaque scene
    drawSkyDome(camX, camY, camZ);
    drawallwings();
    drawflag(0.0f, 0.25f, 45.8f, 1.0f, animTime);
    drawpool();
    drawground();
    drawlawns();
    drawHedges();
    drawBengaliWreaths();
    drawDetailTreesAndStructures(nightFactor);

    // Draw surrounding lake & second bridge pool water BEFORE the central pool stencil pass
    // so the 3D depth buffer is 100% intact and extra water never bleeds over the plaza!
    drawDetailWater(animTime);

    if (camY > waterY) {
        // 2. Stamp visible water pixels into the stencil buffer
        glEnable(GL_STENCIL_TEST);
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        glDepthMask(GL_FALSE);
        glStencilFunc(GL_ALWAYS, 1, 0xFF);
        glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
        drawwaterMask();

        // 3. Reset depth buffer and restrict drawing to stencil == 1
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDepthMask(GL_TRUE);
        glClear(GL_DEPTH_BUFFER_BIT);
        glStencilFunc(GL_EQUAL, 1, 0xFF);
        glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);

        // 4. Draw the mirrored sky & scene across Y = waterY
        glPushMatrix();
            glTranslatef(0.0f, 2.0f * waterY, 0.0f);
            glScalef(1.0f, -1.0f, 1.0f);
            applySkyLightPositions();

            drawSkyDome(camX, camY, camZ);

            GLdouble clipPlane[] = { 0.0, 1.0, 0.0, -waterY };
            glClipPlane(GL_CLIP_PLANE0, clipPlane);
            glEnable(GL_CLIP_PLANE0);

            drawallwings();
            drawflag(0.0f, 0.25f, 45.8f, 1.0f, animTime);
            drawpool();
            drawlawns();
            drawHedges();
            drawBengaliWreaths();
            drawDetailTreesAndStructures(nightFactor);

            glDisable(GL_CLIP_PLANE0);
        glPopMatrix();
        applySkyLightPositions();

        // 5. Blend the shimmering semi-transparent water surface over the reflection
        glEnable(GL_BLEND);
        glDisable(GL_DEPTH_TEST);
        drawwater(animTime);
        glEnable(GL_DEPTH_TEST);
        glDisable(GL_BLEND);
        glDisable(GL_STENCIL_TEST);
    } else {
        glEnable(GL_BLEND);
        glDepthMask(GL_FALSE);
        drawwater(animTime);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }

    drawHUD();
    glutSwapBuffers();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH | GLUT_STENCIL | GLUT_MULTISAMPLE);
    glutInitWindowSize(800, 600);
    glutCreateWindow("Jatiyo Sriti Shoudho");

    glEnable(GL_DEPTH_TEST);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Lighting & color material (sky.cpp manages dynamic sun/moon & night uplights)
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glEnable(GL_NORMALIZE);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    initTextures();
    initFlagTextures();
    resetPlayer();
    resetSkyTime();
    updateWindowTitle();
    glutIgnoreKeyRepeat(1);
    lastFrameTimeMs = glutGet(GLUT_ELAPSED_TIME);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboardDown);
    glutKeyboardUpFunc(keyboardUp);
    glutSpecialFunc(specialKeyDown);
    glutSpecialUpFunc(specialKeyUp);
    glutMouseFunc(mouseClick);
    glutMotionFunc(mouseMotion);
    glutTimerFunc(16, timerUpdate, 0);

    glutMainLoop();
    return 0;
}
