#include "ground.h"
#include "geometry.h"
#include "textures.h"
#include "environment.h"
#include <GL/freeglut.h>
#include <cmath>

namespace {
constexpr float kPi = 3.14159265f;

// Draws a sloped quad from edge (ax, ay, az)-(bx, by, bz) to (cx, cy, cz)-(dx, dy, dz)
void drawSlopedQuad(float ax, float ay, float az,
                    float bx, float by, float bz,
                    float cx, float cy, float cz,
                    float dx, float dy, float dz,
                    float r, float g, float b) {
    glColor3f(r, g, b);
    glBegin(GL_QUADS);
        setTriangleNormal(ax, ay, az, bx, by, bz, cx, cy, cz);
        glVertex3f(ax, ay, az);
        glVertex3f(bx, by, bz);
        glVertex3f(cx, cy, cz);
        glVertex3f(dx, dy, dz);
    glEnd();
}

// Draws a textured vertical brick wall between (x0, z0) and (x1, z1) from yBot to yTop
void drawVerticalEdge(float x0, float z0, float x1, float z1,
                      float yBot, float yTop, float outSignX, float outSignZ,
                      float r, float g, float b, GLuint texId, float tileSize = 2.0f) {
    float dx = x1 - x0;
    float dz = z1 - z0;
    float len = std::sqrt(dx * dx + dz * dz);
    float nx = -dz / len;
    float nz = dx / len;
    if (nx * outSignX + nz * outSignZ < 0.0f) {
        nx = -nx;
        nz = -nz;
    }

    float uLen = len / tileSize;
    float vH = (yTop - yBot) / tileSize;

    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT);
    if (texId != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texId);
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    }
    glColor3f(r, g, b);
    glBegin(GL_QUADS);
        glNormal3f(nx, 0.0f, nz);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(x0, yBot, z0);
        glTexCoord2f(uLen, 0.0f); glVertex3f(x1, yBot, z1);
        glTexCoord2f(uLen, vH);   glVertex3f(x1, yTop, z1);
        glTexCoord2f(0.0f, vH);   glVertex3f(x0, yTop, z0);
    glEnd();
    glPopAttrib();
}

// Draws a regular octagon prism centered at (cx, bottomY, cz)
void drawOctagonTier(float cx, float bottomY, float cz,
                     float radius, float height, float r, float g, float b,
                     GLuint texId, float tileSize = 2.0f) {
    float topY = bottomY + height;
    float vx[8], vz[8];
    for (int i = 0; i < 8; ++i) {
        float a = (i + 0.5f) * (2.0f * kPi / 8.0f);
        vx[i] = cx + radius * std::cos(a);
        vz[i] = cz + radius * std::sin(a);
    }

    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT);
    if (texId != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texId);
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    }

    glColor3f(r, g, b);
    glBegin(GL_POLYGON);
        glNormal3f(0.0f, 1.0f, 0.0f);
        for (int i = 7; i >= 0; --i) {
            glTexCoord2f(vx[i] / tileSize, vz[i] / tileSize);
            glVertex3f(vx[i], topY, vz[i]);
        }
    glEnd();

    glColor3f(r * 0.85f, g * 0.85f, b * 0.85f);
    for (int i = 0; i < 8; ++i) {
        int j = (i + 1) % 8;
        float mx = (vx[i] + vx[j]) * 0.5f - cx;
        float mz = (vz[i] + vz[j]) * 0.5f - cz;
        float len = std::sqrt(mx * mx + mz * mz);
        glBegin(GL_QUADS);
            glNormal3f(mx / len, 0.0f, mz / len);
            glTexCoord2f(0.0f, 0.0f); glVertex3f(vx[i], bottomY, vz[i]);
            glTexCoord2f(1.0f, 0.0f); glVertex3f(vx[j], bottomY, vz[j]);
            glTexCoord2f(1.0f, 0.2f); glVertex3f(vx[j], topY,    vz[j]);
            glTexCoord2f(0.0f, 0.2f); glVertex3f(vx[i], topY,    vz[i]);
        glEnd();
    }
    glPopAttrib();
}

// Draws a small 45-degree aligned recessed square planter in local rotated terrace coordinates
void drawCornerPlanterLocal(float lx, float lz, float size, float baseY) {
    float rimW = 0.22f;
    float rimH = 0.11f;
    float inner = size - 2.0f * rimW;
    GLuint brickTex = getBrickTexture();
    GLuint grassTex = getGrassTexture();

    drawTexturedBox(lx - (size - rimW) * 0.5f, baseY, lz, rimW, rimH, size, 0.86f, 0.35f, 0.25f, brickTex, 1.6f);
    drawTexturedBox(lx + (size - rimW) * 0.5f, baseY, lz, rimW, rimH, size, 0.86f, 0.35f, 0.25f, brickTex, 1.6f);
    drawTexturedBox(lx, baseY, lz - (size - rimW) * 0.5f, inner, rimH, rimW, 0.86f, 0.35f, 0.25f, brickTex, 1.6f);
    drawTexturedBox(lx, baseY, lz + (size - rimW) * 0.5f, inner, rimH, rimW, 0.86f, 0.35f, 0.25f, brickTex, 1.6f);

    drawTexturedBox(lx, baseY, lz, inner, 0.025f, inner, 0.30f, 0.68f, 0.18f, grassTex, 2.5f);

    glPushMatrix();
        glColor3f(0.11f, 0.38f, 0.12f);
        glTranslatef(lx, baseY + 0.22f, lz);
        glutSolidSphere(0.30f, 8, 8);
    glPopMatrix();
}

// Draws a rotated textured curb beam between (x0, z0) and (x1, z1)
void drawCurbSegment(float x0, float z0, float x1, float z1,
                     float baseY, float width, float height,
                     float r, float g, float b, GLuint texId) {
    float dx = x1 - x0;
    float dz = z1 - z0;
    float len = std::sqrt(dx * dx + dz * dz);
    float angleDeg = std::atan2(dx, dz) * (180.0f / kPi);
    glPushMatrix();
        glTranslatef((x0 + x1) * 0.5f, 0.0f, (z0 + z1) * 0.5f);
        glRotatef(angleDeg, 0.0f, 1.0f, 0.0f);
        drawTexturedBox(0.0f, baseY, 0.0f, width, height, len, r, g, b, texId, 1.8f);
    glPopMatrix();
}

void drawWaterSheet(float minX, float maxX, float minZ, float maxZ,
                    float y, int nxCells, int nzCells, float animTime,
                    float baseR, float baseG, float baseB, float baseAlpha) {
    for (int iz = 0; iz < nzCells; ++iz) {
        float z0 = minZ + (maxZ - minZ) * (static_cast<float>(iz) / nzCells);
        float z1 = minZ + (maxZ - minZ) * (static_cast<float>(iz + 1) / nzCells);

        glBegin(GL_QUAD_STRIP);
        for (int ix = 0; ix <= nxCells; ++ix) {
            float x = minX + (maxX - minX) * (static_cast<float>(ix) / nxCells);

            auto emit = [&](float px, float pz) {
                float w1 = std::sin(px * 0.45f + pz * 0.35f - animTime * 1.6f);
                float w2 = std::cos(px * 0.72f - pz * 0.55f + animTime * 1.2f);
                float nx = 0.045f * std::cos(px * 0.45f + pz * 0.35f - animTime * 1.6f);
                float nz = 0.045f * std::sin(px * 0.72f - pz * 0.55f + animTime * 1.2f);
                float ny = 1.0f;
                float len = std::sqrt(nx * nx + ny * ny + nz * nz);
                float shimmer = 0.025f * (w1 + 0.6f * w2);
                glColor4f(baseR + shimmer * 0.4f, baseG + shimmer * 0.5f, baseB + shimmer * 0.5f, baseAlpha);
                glNormal3f(nx / len, ny / len, nz / len);
                glVertex3f(px, y, pz);
            };
            emit(x, z0);
            emit(x, z1);
        }
        glEnd();
    }
}
} // namespace

void drawground() {
    GLuint brickTex = getBrickTexture();
    GLuint grassTex = getGrassTexture();
    GLuint stoneTex = getStoneTexture();
    bool showDetails = areDetailsEnabled();

    const float brickR = 0.86f, brickG = 0.37f, brickB = 0.27f;
    const float edgeR  = 0.70f, edgeG  = 0.28f, edgeB  = 0.20f;
    const float plazaY = 0.25f;

    // 1. Surrounding terrain: either continuous park grass OR surrounding lake basin + outer banks
    if (!showDetails) {
        drawTexturedBox(0.0f, -0.85f, 15.0f, 280.0f, 0.50f, 280.0f,
                        0.24f, 0.54f, 0.22f, grassTex, 7.0f);
    } else {
        // Deep lake bed covering the moat basin (top at Y = -1.35f)
        drawbox(0.0f, -1.55f, 15.0f, 300.0f, 0.20f, 290.0f, 0.06f, 0.16f, 0.17f);

        // Outer park forest banks framing the surrounding lake (top at Y = -0.45f)
        drawTexturedBox(   0.0f, -1.35f, -70.0f, 290.0f, 0.90f,  96.0f, 0.22f, 0.50f, 0.20f, grassTex, 7.0f); // North bank (Z <= -22)
        drawTexturedBox(-101.0f, -1.35f,  60.0f,  90.0f, 0.90f, 180.0f, 0.22f, 0.50f, 0.20f, grassTex, 7.0f); // West bank (X <= -56)
        drawTexturedBox( 101.0f, -1.35f,  60.0f,  90.0f, 0.90f, 180.0f, 0.22f, 0.50f, 0.20f, grassTex, 7.0f); // East bank (X >= 56)
        drawTexturedBox(   0.0f, -1.35f, 121.0f, 112.0f, 0.90f,  58.0f, 0.23f, 0.52f, 0.21f, grassTex, 7.0f); // South bank (Z >= 92)

        // Sloped green shorelines around the outer lake banks
        drawSlopedQuad(-56.0f, -0.45f, -22.0f,  56.0f, -0.45f, -22.0f,
                        52.0f, -1.15f, -18.0f, -52.0f, -1.15f, -18.0f, 0.18f, 0.44f, 0.18f);
        drawSlopedQuad(-56.0f, -0.45f,  92.0f, -56.0f, -0.45f, -22.0f,
                       -52.0f, -1.15f, -18.0f, -52.0f, -1.15f,  88.0f, 0.18f, 0.44f, 0.18f);
        drawSlopedQuad( 56.0f, -0.45f, -22.0f,  56.0f, -0.45f,  92.0f,
                        52.0f, -1.15f,  88.0f,  52.0f, -1.15f, -18.0f, 0.18f, 0.44f, 0.18f);
        drawSlopedQuad(-56.0f, -0.45f,  92.0f,  56.0f, -0.45f,  92.0f,
                        52.0f, -1.15f,  88.0f, -52.0f, -1.15f,  88.0f, 0.18f, 0.44f, 0.18f);
    }

    // 2. Unified Y = 0.25f 45-degree Diamond Terracotta Plaza with clean central pool cutout
    drawTexturedFlatQuad(-5.0f, -7.5f, -5.0f, 13.0f,  5.0f, 13.0f,  5.0f, -7.5f,
                         plazaY, brickR, brickG, brickB, brickTex, 2.4f, true);
    drawTexturedFlatQuad(-5.0f, 45.0f, -5.0f, 55.5f,  5.0f, 55.5f,  5.0f, 45.0f,
                         plazaY, brickR, brickG, brickB, brickTex, 2.4f, true);

    float skirtBotY = showDetails ? -1.15f : -0.35f;

    for (int side = -1; side <= 1; side += 2) {
        float s = static_cast<float>(side);

        // Rear monument pad flank
        drawTexturedFlatQuad(s * 5.0f, -7.5f, s * 18.3f, -7.5f,
                             s * 18.3f, 9.5f, s *  5.0f,  9.5f,
                             plazaY, brickR, brickG, brickB, brickTex, 2.4f, true);

        // Upper and lower diamond halves around the reflecting pool
        drawTexturedFlatQuad(s * 5.0f,  9.5f, s * 18.3f,  9.5f,
                             s * 38.3f, 29.5f, s *  5.0f, 29.5f,
                             plazaY, brickR, brickG, brickB, brickTex, 2.4f, true);
        drawTexturedFlatQuad(s * 5.0f, 29.5f, s * 38.3f, 29.5f,
                             s * 12.3f, 55.5f, s *  5.0f, 55.5f,
                             plazaY, brickR, brickG, brickB, brickTex, 2.4f, true);

        // Brick retaining walls along outer diagonal & rear edges
        drawVerticalEdge(s * 18.3f, -7.5f, s * 18.3f,  9.5f, -0.35f, plazaY, s,  0.0f, edgeR, edgeG, edgeB, brickTex);
        drawVerticalEdge(s * 18.3f,  9.5f, s * 38.3f, 29.5f, -0.35f, plazaY, s, -1.0f, edgeR, edgeG, edgeB, brickTex);
        drawVerticalEdge(s * 38.3f, 29.5f, s * 12.3f, 55.5f, -0.35f, plazaY, s,  1.0f, edgeR, edgeG, edgeB, brickTex);

        // 3. Parallel-sided rear-diagonal outer green lawn strip (Photos 1, 2, 3)
        drawTexturedFlatQuad(s * 18.3f,  1.1f, s * 18.3f,  9.5f,
                             s * 38.3f, 29.5f, s * 46.7f, 29.5f,
                             0.14f, 0.30f, 0.66f, 0.19f, grassTex, 4.5f, true);
        drawVerticalEdge(s * 18.3f, 1.1f, s * 46.7f, 29.5f, -0.35f, 0.14f, s, -1.0f, 0.22f, 0.48f, 0.18f, grassTex, 3.0f);

        // 4. 45-degree rotated protruding corner brick terrace + 3 aligned planters (Photo 2)
        glPushMatrix();
            glTranslatef(s * 39.2f, 0.0f, 29.5f);
            glRotatef(s * 45.0f, 0.0f, 1.0f, 0.0f);
            drawTexturedBox(0.0f, -0.35f, 0.0f, 10.6f, 0.604f, 10.6f,
                            brickR, brickG, brickB, brickTex, 2.4f);

            drawCornerPlanterLocal( s * 2.5f,  2.5f, 1.95f, 0.254f);
            drawCornerPlanterLocal( s * 2.5f, -2.1f, 1.95f, 0.254f);
            drawCornerPlanterLocal(-s * 2.1f,  2.5f, 1.95f, 0.254f);
        glPopMatrix();

        // Grassy island shelf & embankments descending to outer ground or into the surrounding moat
        if (!showDetails) {
            drawSlopedQuad(s * 38.3f, 0.05f, 29.5f, s * 12.3f,  0.05f, 55.5f,
                           s * 14.5f, -0.35f, 57.7f, s * 40.5f, -0.35f, 29.5f, 0.20f, 0.48f, 0.19f);
        } else {
            // Wide lush grassy island banks framing the plaza before dipping into the lake
            drawTexturedFlatQuad(s * 18.3f, -7.5f, s * 23.0f, -12.0f,
                                 s * 50.5f, 29.5f, s * 46.7f,  29.5f,
                                 -0.10f, 0.22f, 0.52f, 0.20f, grassTex, 6.0f, true);
            drawTexturedFlatQuad(s * 50.5f, 29.5f, s * 43.0f,  29.5f,
                                 s * 12.3f, 55.5f, s * 16.5f,  61.5f,
                                 -0.10f, 0.22f, 0.52f, 0.20f, grassTex, 6.0f, true);

            drawSlopedQuad(s * 23.0f, -0.10f, -12.0f, s * 50.5f, -0.10f,  29.5f,
                           s * 53.0f, skirtBotY, 29.5f, s * 25.5f, skirtBotY, -14.5f, 0.18f, 0.44f, 0.18f);
            drawSlopedQuad(s * 50.5f, -0.10f,  29.5f, s * 16.5f, -0.10f,  61.5f,
                           s * 18.5f, skirtBotY, 64.0f, s * 53.0f, skirtBotY,  29.5f, 0.18f, 0.44f, 0.18f);
        }
    }

    // Rear retaining wall (and rear grassy slope into the moat when details enabled)
    drawVerticalEdge(-18.3f, -7.5f, 18.3f, -7.5f, -0.35f, plazaY, 0.0f, -1.0f, edgeR, edgeG, edgeB, brickTex);
    if (showDetails) {
        drawTexturedFlatQuad(-18.3f, -7.5f, -23.0f, -12.0f, 23.0f, -12.0f, 18.3f, -7.5f,
                             -0.10f, 0.22f, 0.52f, 0.20f, grassTex, 6.0f, false);
        drawSlopedQuad(-23.0f, -0.10f, -12.0f,  23.0f, -0.10f, -12.0f,
                        25.5f, skirtBotY, -14.5f, -25.5f, skirtBotY, -14.5f, 0.18f, 0.44f, 0.18f);
        // Front slope into moat under entrance stairs
        drawSlopedQuad(-16.5f, -0.10f, 61.5f,  16.5f, -0.10f, 61.5f,
                        18.5f, skirtBotY, 64.0f, -18.5f, skirtBotY, 64.0f, 0.18f, 0.44f, 0.18f);
    }

    // 5. Front Memorial Forecourt (Photos 1 & 2)
    for (int side = -1; side <= 1; side += 2) {
        float s = static_cast<float>(side);
        drawCurbSegment(s * 5.2f, 45.3f, s * 10.8f, 50.9f, plazaY, 0.42f, 0.11f, 0.80f, 0.32f, 0.23f, brickTex);
        drawCurbSegment(s * 10.8f, 50.9f, s * 8.6f, 53.1f, plazaY, 0.42f, 0.11f, 0.80f, 0.32f, 0.23f, brickTex);
    }

    // Raised octagonal brick memorial altar centered at (0, 50.0)
    drawOctagonTier(0.0f, plazaY,         50.0f, 2.30f, 0.07f,  0.84f, 0.35f, 0.25f, brickTex, 1.8f);
    drawOctagonTier(0.0f, plazaY + 0.07f, 50.0f, 1.75f, 0.07f,  0.90f, 0.39f, 0.28f, brickTex, 1.8f);
    drawOctagonTier(0.0f, plazaY + 0.14f, 50.0f, 1.48f, 0.015f, 0.92f, 0.91f, 0.88f, stoneTex, 1.6f);

    // Signature pale-white semi-hexagonal stepped curb in front of the altar (Photos 1 & 2)
    drawTexturedBox(0.0f, plazaY, 54.9f, 8.8f, 0.03f, 0.85f, 0.93f, 0.93f, 0.90f, stoneTex, 1.8f);
    drawCurbSegment(-4.3f, 54.9f, -7.2f, 52.0f, plazaY, 0.80f, 0.03f, 0.93f, 0.93f, 0.90f, stoneTex);
    drawCurbSegment( 4.3f, 54.9f,  7.2f, 52.0f, plazaY, 0.80f, 0.03f, 0.93f, 0.93f, 0.90f, stoneTex);

    // 6. Grand Flared Front Entrance Stairs (Z: 55.5 -> 62.5, Y: 0.25 -> -0.30, 10 risers)
    for (int i = 0; i < 10; ++i) {
        float t0 = i / 10.0f;
        float t1 = (i + 1) / 10.0f;
        float yTop = plazaY - t1 * 0.55f;
        float z0 = 55.5f + t0 * 7.0f;
        float z1 = 55.5f + t1 * 7.0f;
        float w = 24.6f - t0 * 10.6f;
        float shade = 1.0f - (i % 2) * 0.035f;
        drawTexturedBox(0.0f, -0.35f, (z0 + z1) * 0.5f, w, yTop + 0.35f, (z1 - z0) + 0.03f,
                        brickR * shade, brickG * shade, brickB * shade, brickTex, 2.2f);
    }

    // 45-degree diagonal stepped brick flank wings on left & right of the front stairs (Photo 1)
    for (int side = -1; side <= 1; side += 2) {
        float s = static_cast<float>(side);
        glPushMatrix();
            glTranslatef(s * 14.5f, 0.0f, 56.8f);
            glRotatef(s * -45.0f, 0.0f, 1.0f, 0.0f);
            for (int i = 0; i < 8; ++i) {
                float yTop = plazaY - (i + 1) * (0.55f / 8.0f);
                float zOff = i * 0.42f;
                float shade = 1.0f - (i % 2) * 0.035f;
                drawTexturedBox(0.0f, -0.35f, zOff, 7.2f, yTop + 0.35f, 0.44f,
                                brickR * shade, brickG * shade, brickB * shade, brickTex, 2.2f);
            }
        glPopMatrix();
    }

    // 7. Front Entrance Causeway / Bridge (Z: 62.5 -> 92.0, top at Y = -0.30f)
    if (!showDetails) {
        // Solid terracotta causeway (no second pool or bridge piers)
        drawTexturedBox(0.0f, -0.45f, 77.25f, 14.0f, 0.15f, 29.5f, brickR, brickG, brickB, brickTex, 2.4f);
    } else {
        // Entrance brick bridge spanning the lake with the embedded Second Reflecting Pool (X: -4.2..4.2, Z: 71..83)
        drawTexturedBox( 0.0f, -0.55f, 66.75f, 14.0f, 0.25f,  8.5f, brickR, brickG, brickB, brickTex, 2.4f); // North bridge deck
        drawTexturedBox( 0.0f, -0.55f, 87.50f, 14.0f, 0.25f,  9.0f, brickR, brickG, brickB, brickTex, 2.4f); // South bridge deck
        drawTexturedBox(-5.6f, -0.55f, 77.00f,  2.8f, 0.25f, 12.0f, brickR, brickG, brickB, brickTex, 2.4f); // Left bridge walkway
        drawTexturedBox( 5.6f, -0.55f, 77.00f,  2.8f, 0.25f, 12.0f, brickR, brickG, brickB, brickTex, 2.4f); // Right bridge walkway

        // Second reflecting pool floor, white marble coping rim & non-overlapping inner stone walls
        drawbox(0.0f, -0.66f, 77.0f, 8.4f, 0.06f, 12.0f, 0.07f, 0.18f, 0.17f);
        const float rimR = 0.92f, rimG = 0.92f, rimB = 0.89f;
        drawTexturedBox(-4.35f, -0.30f, 77.00f, 0.30f, 0.025f, 12.60f, rimR, rimG, rimB, stoneTex, 2.0f);
        drawTexturedBox( 4.35f, -0.30f, 77.00f, 0.30f, 0.025f, 12.60f, rimR, rimG, rimB, stoneTex, 2.0f);
        drawTexturedBox( 0.00f, -0.30f, 70.85f, 9.00f, 0.025f,  0.30f, rimR, rimG, rimB, stoneTex, 2.0f);
        drawTexturedBox( 0.00f, -0.30f, 83.15f, 9.00f, 0.025f,  0.30f, rimR, rimG, rimB, stoneTex, 2.0f);

        const float wallR = 0.84f, wallG = 0.84f, wallB = 0.82f;
        drawTexturedBox(-4.16f, -0.60f, 77.00f, 0.08f, 0.30f, 12.00f, wallR, wallG, wallB, stoneTex, 2.0f);
        drawTexturedBox( 4.16f, -0.60f, 77.00f, 0.08f, 0.30f, 12.00f, wallR, wallG, wallB, stoneTex, 2.0f);
        drawTexturedBox( 0.00f, -0.60f, 71.04f, 8.24f, 0.30f,  0.08f, wallR, wallG, wallB, stoneTex, 2.0f);
        drawTexturedBox( 0.00f, -0.60f, 82.96f, 8.24f, 0.30f,  0.08f, wallR, wallG, wallB, stoneTex, 2.0f);

        // Bridge support piers descending into the lake bed
        for (int p = 0; p < 3; ++p) {
            float pz = 66.5f + p * 10.5f;
            drawTexturedBox(-6.1f, -1.35f, pz, 1.2f, 0.82f, 1.5f, edgeR * 0.8f, edgeG * 0.8f, edgeB * 0.8f, brickTex, 1.8f);
            drawTexturedBox( 6.1f, -1.35f, pz, 1.2f, 0.82f, 1.5f, edgeR * 0.8f, edgeG * 0.8f, edgeB * 0.8f, brickTex, 1.8f);
        }
    }

    // Bridge / causeway side parapets & South Arrival Plaza (top at Y = -0.30f)
    drawTexturedBox( -6.82f, -0.30f, 77.25f,  0.36f, 0.14f, 29.5f, edgeR,  edgeG,  edgeB,  brickTex, 1.8f);
    drawTexturedBox(  6.82f, -0.30f, 77.25f,  0.36f, 0.14f, 29.5f, edgeR,  edgeG,  edgeB,  brickTex, 1.8f);

    drawTexturedBox(  0.0f, -0.45f,  98.0f, 44.0f, 0.15f, 12.0f, brickR, brickG, brickB, brickTex, 2.4f);
    drawTexturedBox(  0.0f, -0.45f, 117.5f, 12.0f, 0.15f, 27.0f, brickR, brickG, brickB, brickTex, 2.4f);
    drawTexturedBox(-35.0f, -0.45f,  96.0f, 26.0f, 0.15f,  4.0f, brickR, brickG, brickB, brickTex, 2.4f);
    drawTexturedBox( 35.0f, -0.45f,  96.0f, 26.0f, 0.15f,  4.0f, brickR, brickG, brickB, brickTex, 2.4f);
}

void drawDetailWater(float animTime) {
    if (!areDetailsEnabled()) return;

    // Drawn BEFORE the central pool stencil pass while the 3D depth buffer is completely intact!
    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_LIGHTING_BIT | GL_COLOR_BUFFER_BIT);
    glEnable(GL_BLEND);
    glDepthMask(GL_FALSE);

    GLfloat specular[] = { 0.78f, 0.82f, 0.85f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 52.0f);

    // 1. Surrounding emerald-green moat / lake surface at Y = -0.95f
    drawWaterSheet(-125.0f, 125.0f, -95.0f, 130.0f, -0.95f, 36, 36, animTime,
                   0.13f, 0.34f, 0.35f, 0.80f);

    // 2. Second reflecting pool water surface inside the entrance bridge at Y = -0.40f
    drawWaterSheet(-4.13f, 4.13f, 71.07f, 82.93f, -0.40f, 12, 18, animTime,
                   0.13f, 0.35f, 0.38f, 0.68f);

    glPopAttrib();
}
