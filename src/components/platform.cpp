#include "platform.h"
#include "textures.h"
#include <GL/freeglut.h>
#include <cmath>

namespace {
// Draws a beveled hexagonal brick terrace prism from yBot to yTop (matching Photo 1 & Photo 3)
void drawBeveledPodiumTier(float halfW, float backZ, float sideFrontZ,
                           float frontHalfW, float frontZ,
                           float yBot, float yTop,
                           float r, float g, float b, GLuint texId) {
    // 6 perimeter vertices in counter-clockwise order looking down (-Y)
    float vx[6] = { -halfW,  halfW,  halfW,      frontHalfW, -frontHalfW, -halfW };
    float vz[6] = {  backZ,  backZ,  sideFrontZ, frontZ,      frontZ,      sideFrontZ };
    const float tile = 2.2f;

    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT);
    if (texId != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texId);
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    }

    // Top terrace surface
    glColor3f(r, g, b);
    glBegin(GL_POLYGON);
        glNormal3f(0.0f, 1.0f, 0.0f);
        for (int i = 5; i >= 0; --i) {
            glTexCoord2f(vx[i] / tile, vz[i] / tile);
            glVertex3f(vx[i], yTop, vz[i]);
        }
    glEnd();

    // Vertical brick riser walls
    glColor3f(r * 0.82f, g * 0.82f, b * 0.82f);
    for (int i = 0; i < 6; ++i) {
        int j = (i + 1) % 6;
        float dx = vx[j] - vx[i];
        float dz = vz[j] - vz[i];
        float len = std::sqrt(dx * dx + dz * dz);
        // Outward normal for clockwise edge traversal around (0, 0)
        float nx = dz / len;
        float nz = -dx / len;
        // Verify outward from centroid (0, 0)
        float mx = (vx[i] + vx[j]) * 0.5f;
        float mz = (vz[i] + vz[j]) * 0.5f;
        if (nx * mx + nz * mz < 0.0f) {
            nx = -nx;
            nz = -nz;
        }

        float uLen = len / tile;
        float vH = (yTop - yBot) / tile;
        glBegin(GL_QUADS);
            glNormal3f(nx, 0.0f, nz);
            glTexCoord2f(0.0f, 0.0f); glVertex3f(vx[i], yBot, vz[i]);
            glTexCoord2f(uLen, 0.0f); glVertex3f(vx[j], yBot, vz[j]);
            glTexCoord2f(uLen, vH);   glVertex3f(vx[j], yTop, vz[j]);
            glTexCoord2f(0.0f, vH);   glVertex3f(vx[i], yTop, vz[i]);
        glEnd();
    }

    glPopAttrib();
}
} // namespace

void drawplatform() {
    GLuint brickTex = getBrickTexture();
    const float baseY = 0.25f;  // Unified plaza surface
    const float topY  = 1.20f;  // Exact monument wing base in monument.cpp (untouched!)

    // 14 crisp beveled hexagonal terraced brick risers climbing smoothly from 0.25 -> 1.20
    const int kSteps = 14;
    const float stepH = (topY - baseY) / kSteps;

    for (int i = 0; i < kSteps; ++i) {
        float t = static_cast<float>(i) / (kSteps - 1);
        float yBot = baseY + i * stepH;
        float yTop = yBot + stepH;

        // Add subtle ceremonial terrace landings at 1/3 and 2/3 height like Photo 3
        float terraceBias = t;
        float halfW      = 17.6f - terraceBias * 2.4f; // 17.6 -> 15.2
        float backZ      = -7.3f + terraceBias * 0.6f; // -7.3 -> -6.7
        float sideFrontZ =  6.6f - terraceBias * 1.2f; //  6.6 ->  5.4
        float frontHalfW =  8.8f - terraceBias * 1.4f; //  8.8 ->  7.4
        float frontZ     = 10.6f - terraceBias * 2.8f; // 10.6 ->  7.8

        float shade = 0.90f + 0.10f * t - (i % 2) * 0.03f;
        drawBeveledPodiumTier(halfW, backZ, sideFrontZ, frontHalfW, frontZ,
                              yBot, yTop,
                              0.86f * shade, 0.37f * shade, 0.27f * shade,
                              brickTex);
    }
}
