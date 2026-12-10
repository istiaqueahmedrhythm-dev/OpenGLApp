#include "environment.h"
#include "geometry.h"
#include "textures.h"
#include <GL/freeglut.h>
#include <algorithm>
#include <cmath>
#include <vector>

namespace {
constexpr float kPi = 3.14159265f;
bool detailsEnabled = false;
bool wreathsEnabled = false;

struct TreeDef {
    float x, y, z;
    float scale;
    float shade;
    bool isPalm;
    bool onIsland;
};

const std::vector<TreeDef>& getTrees() {
    static std::vector<TreeDef> trees;
    if (!trees.empty()) return trees;

    // 1. Dense forest backdrop behind the monument across the rear lake bank (Photo 3)
    for (int i = 0; i < 24; ++i) {
        float x = -66.0f + i * 5.7f + ((i % 3) - 1) * 1.1f;
        float z1 = -26.5f - (i % 4) * 2.2f;
        float s1 = 1.15f + (i % 5) * 0.24f;
        trees.push_back({ x, -0.45f, z1, s1, 0.86f + (i % 3) * 0.09f, false, false });

        if (i % 2 == 0) {
            float z2 = -37.5f - ((i + 1) % 3) * 3.0f;
            float s2 = 1.45f + (i % 4) * 0.28f;
            trees.push_back({ x + 2.4f, -0.45f, z2, s2, 0.78f + (i % 4) * 0.08f, false, false });
        }
    }

    // 2. West & East outer lake shore forest
    for (int i = 0; i < 15; ++i) {
        float z = -18.0f + i * 7.8f;
        for (int side = -1; side <= 1; side += 2) {
            float x1 = side * (59.5f + (i % 3) * 3.2f);
            float s1 = 1.20f + (i % 4) * 0.25f;
            trees.push_back({ x1, -0.45f, z, s1, 0.85f + ((i + (side > 0 ? 1 : 0)) % 3) * 0.08f, false, false });

            if (i % 2 == 1) {
                float x2 = side * (69.5f + (i % 4) * 2.8f);
                trees.push_back({ x2, -0.45f, z + 3.2f, s1 * 1.2f, 0.78f, false, false });
            }
        }
    }

    // 3. South outer park bank flanking the arrival plaza
    for (int side = -1; side <= 1; side += 2) {
        for (int i = 0; i < 5; ++i) {
            float x = side * (25.5f + i * 7.2f);
            float z = 96.5f + (i % 2) * 5.5f;
            trees.push_back({ x, -0.45f, z, 1.25f + (i % 3) * 0.22f, 0.90f, false, false });
        }
    }

    // 4. Shady trees on the grassy plaza island flanks (Photos 1 & 2)
    const float islandCoords[][3] = {
        { -20.5f, -0.10f, 52.8f },
        { -26.0f, -0.10f, 47.5f },
        { -31.8f, -0.10f, 41.8f },
        { -37.2f, -0.10f, 36.5f },
        {  20.5f, -0.10f, 52.8f },
        {  26.0f, -0.10f, 47.5f },
        {  31.8f, -0.10f, 41.8f },
        {  37.2f, -0.10f, 36.5f },
        { -21.5f, -0.10f, -3.5f },
        {  21.5f, -0.10f, -3.5f }
    };
    for (int i = 0; i < 10; ++i) {
        trees.push_back({
            islandCoords[i][0], islandCoords[i][1], islandCoords[i][2],
            1.05f + (i % 3) * 0.16f, 0.92f + (i % 2) * 0.08f, false, true
        });
    }

    // 5. Tall palm trees near the front corners (Photo 3 foreground)
    trees.push_back({  16.6f, -0.05f, 56.2f, 1.15f, 1.00f, true, true });
    trees.push_back({  18.4f, -0.05f, 54.6f, 0.95f, 0.95f, true, true });
    trees.push_back({ -16.8f, -0.05f, 55.8f, 1.10f, 1.00f, true, true });

    return trees;
}

void pushCircleOutOfSegment(float& px, float& pz, float radius,
                            float ax, float az, float bx, float bz, float halfThickness) {
    float abx = bx - ax;
    float abz = bz - az;
    float abLenSq = abx * abx + abz * abz;
    float t = 0.0f;
    if (abLenSq > 1e-6f) {
        t = ((px - ax) * abx + (pz - az) * abz) / abLenSq;
        t = std::max(0.0f, std::min(1.0f, t));
    }
    float cx = ax + t * abx;
    float cz = az + t * abz;
    float dx = px - cx;
    float dz = pz - cz;
    float minDist = radius + halfThickness;
    float distSq = dx * dx + dz * dz;
    if (distSq >= minDist * minDist) return;

    if (distSq > 1e-6f) {
        float dist = std::sqrt(distSq);
        float push = minDist - dist;
        px += (dx / dist) * push;
        pz += (dz / dist) * push;
    } else {
        float len = std::sqrt(abLenSq);
        if (len > 1e-6f) {
            px += (-abz / len) * minDist;
            pz += (abx / len) * minDist;
        }
    }
}

void pushCircleOutOfPoint(float& px, float& pz, float cx, float cz, float minDist) {
    float dx = px - cx;
    float dz = pz - cz;
    float distSq = dx * dx + dz * dz;
    if (distSq >= minDist * minDist) return;

    if (distSq > 1e-6f) {
        float dist = std::sqrt(distSq);
        float push = minDist - dist;
        px += (dx / dist) * push;
        pz += (dz / dist) * push;
    } else {
        px += minDist;
    }
}

void drawSculptedHedgeRun(float baseY, float width, float height, float len) {
    drawbox(0.0f, baseY, 0.0f, width, height, len, 0.09f, 0.34f, 0.10f);
    drawbox(0.0f, baseY + height, 0.0f, width * 0.84f, 0.08f, len, 0.15f, 0.46f, 0.13f);

    int tufts = static_cast<int>(len / 1.35f);
    for (int i = 0; i < tufts; ++i) {
        float zPos = -len * 0.5f + (i + 0.5f) * (len / tufts);
        float shade = 0.92f + (i % 3) * 0.06f;
        glPushMatrix();
            glColor3f(0.11f * shade, 0.40f * shade, 0.11f * shade);
            glTranslatef(0.0f, baseY + height + 0.04f, zPos);
            glScalef(0.85f, 0.65f, 1.05f);
            glutSolidSphere(width * 0.52f, 7, 6);
        glPopMatrix();
    }
}

void drawBroadleafTree(const TreeDef& t) {
    float trunkH = 1.45f * t.scale;
    float trunkR = 0.18f * t.scale;

    glPushMatrix();
        glTranslatef(t.x, t.y, t.z);
        drawbox(0.0f, 0.0f, 0.0f, trunkR * 1.6f, trunkH, trunkR * 1.6f, 0.34f, 0.22f, 0.13f);

        float g1 = 0.38f * t.shade;
        float g2 = 0.45f * t.shade;
        glColor3f(0.11f * t.shade, g1, 0.12f * t.shade);
        glPushMatrix();
            glTranslatef(0.0f, trunkH + 0.55f * t.scale, 0.0f);
            glScalef(1.18f, 0.85f, 1.18f);
            glutSolidSphere(1.05f * t.scale, 8, 7);
        glPopMatrix();

        glColor3f(0.15f * t.shade, g2, 0.14f * t.shade);
        glPushMatrix();
            glTranslatef(0.35f * t.scale, trunkH + 0.82f * t.scale, 0.20f * t.scale);
            glutSolidSphere(0.75f * t.scale, 8, 7);
        glPopMatrix();

        glPushMatrix();
            glTranslatef(-0.35f * t.scale, trunkH + 0.72f * t.scale, -0.22f * t.scale);
            glutSolidSphere(0.72f * t.scale, 8, 7);
        glPopMatrix();
    glPopMatrix();
}

void drawPalmTree(const TreeDef& t) {
    float segH = 0.65f * t.scale;
    glPushMatrix();
        glTranslatef(t.x, t.y, t.z);

        float curX = 0.0f, curY = 0.0f;
        for (int i = 0; i < 6; ++i) {
            float w = (0.17f - i * 0.015f) * t.scale;
            drawbox(curX, curY, 0.0f, w, segH + 0.03f, w, 0.42f, 0.30f, 0.20f);
            curY += segH;
            curX += 0.04f * t.scale;
        }

        glTranslatef(curX, curY, 0.0f);
        glColor3f(0.16f * t.shade, 0.48f * t.shade, 0.14f * t.shade);
        for (int f = 0; f < 7; ++f) {
            float angle = f * (360.0f / 7.0f);
            glPushMatrix();
                glRotatef(angle, 0.0f, 1.0f, 0.0f);
                glRotatef(22.0f, 0.0f, 0.0f, 1.0f);
                glTranslatef(0.75f * t.scale, 0.0f, 0.0f);
                glScalef(1.55f * t.scale, 0.08f * t.scale, 0.26f * t.scale);
                glutSolidSphere(0.55f, 6, 5);
            glPopMatrix();
        }
    glPopMatrix();
}

// Low architectural walkway bollard light (lantern glows warm gold at dusk/night)
void drawBollardLight(float x, float baseY, float z, float nightFactor) {
    // Dark bronze base & shaft (~3 ft tall -> 0.32 units)
    drawbox(x, baseY, z, 0.14f, 0.04f, 0.14f, 0.22f, 0.20f, 0.18f);
    drawbox(x, baseY + 0.04f, z, 0.09f, 0.22f, 0.09f, 0.28f, 0.24f, 0.22f);

    // Glowing lantern head
    glPushAttrib(GL_LIGHTING_BIT);
    GLfloat emissive[] = { 0.95f * nightFactor, 0.68f * nightFactor, 0.22f * nightFactor, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emissive);
    drawbox(x, baseY + 0.26f, z, 0.085f, 0.075f, 0.085f,
            0.94f, 0.86f - 0.12f * nightFactor, 0.68f - 0.28f * nightFactor);
    glPopAttrib();

    // Small cap roof
    drawbox(x, baseY + 0.335f, z, 0.125f, 0.025f, 0.125f, 0.24f, 0.21f, 0.19f);
}

// Traditional Bengali ceremonial upright flower wreath (Pushpostobok) on a bamboo easel stand
// style: 0 = Victory Day (green/red/marigold), 1 = Marigold & Crimson Rose, 2 = Rajanigandha White & Marigold
void drawBengaliEaselWreath(float x, float baseY, float z, float yawDeg, float scale, int style) {
    glPushMatrix();
        glTranslatef(x, baseY, z);
        glRotatef(yawDeg, 0.0f, 1.0f, 0.0f);
        glScalef(scale, scale, scale);

        // Bamboo tripod easel stand (natural warm bamboo tones)
        glPushMatrix();
            glTranslatef(-0.15f, 0.0f, 0.03f);
            glRotatef(-10.0f, 0.0f, 0.0f, 1.0f);
            drawbox(0.0f, 0.0f, 0.0f, 0.026f, 0.54f, 0.026f, 0.56f, 0.44f, 0.22f);
        glPopMatrix();
        glPushMatrix();
            glTranslatef(0.15f, 0.0f, 0.03f);
            glRotatef(10.0f, 0.0f, 0.0f, 1.0f);
            drawbox(0.0f, 0.0f, 0.0f, 0.026f, 0.54f, 0.026f, 0.56f, 0.44f, 0.22f);
        glPopMatrix();
        glPushMatrix();
            glTranslatef(0.0f, 0.0f, -0.17f);
            glRotatef(20.0f, 1.0f, 0.0f, 0.0f);
            drawbox(0.0f, 0.0f, 0.0f, 0.026f, 0.53f, 0.026f, 0.48f, 0.37f, 0.19f);
        glPopMatrix();
        // Horizontal bamboo crossbar supporting the wreath
        drawbox(0.0f, 0.22f, 0.03f, 0.28f, 0.022f, 0.022f, 0.52f, 0.40f, 0.20f);

        // Tilted floral wreath disc resting cleanly on the easel
        glPushMatrix();
            glTranslatef(0.0f, 0.39f, 0.05f);
            glRotatef(-12.0f, 1.0f, 0.0f, 0.0f);

            // Lush deep-green leaf backing wreath (overlapping foliage ring)
            const int leafCount = 18;
            const float outerR = 0.205f;
            for (int i = 0; i < leafCount; ++i) {
                float a = i * (2.0f * kPi / leafCount);
                glColor3f(0.07f, 0.34f + (i % 2) * 0.05f, 0.12f);
                glPushMatrix();
                    glTranslatef(outerR * std::cos(a), outerR * std::sin(a), -0.015f);
                    glScalef(1.15f, 1.15f, 0.55f);
                    glutSolidSphere(0.062f, 6, 5);
                glPopMatrix();
            }

            // Outer floral ring: lush Bengali marigold (gada phul) / white tuberose / crimson rose
            const int outerBlooms = 16;
            const float bloomR = 0.185f;
            for (int i = 0; i < outerBlooms; ++i) {
                float a = i * (2.0f * kPi / outerBlooms);
                if (style == 0) {
                    // Victory Day: golden marigold & orange marigold alternating
                    if (i % 2 == 0) glColor3f(1.00f, 0.56f, 0.05f); // Deep orange marigold
                    else            glColor3f(1.00f, 0.80f, 0.10f); // Bright yellow marigold
                } else if (style == 1) {
                    // Marigold & crimson rose
                    if (i % 3 == 0) glColor3f(0.92f, 0.14f, 0.20f); // Crimson rose
                    else            glColor3f(1.00f, 0.62f, 0.06f); // Marigold orange
                } else {
                    // White Rajanigandha (tuberose) & golden marigold
                    if (i % 2 == 0) glColor3f(0.97f, 0.96f, 0.91f); // Jasmine / tuberose white
                    else            glColor3f(1.00f, 0.76f, 0.12f); // Golden marigold
                }
                glPushMatrix();
                    glTranslatef(bloomR * std::cos(a), bloomR * std::sin(a), 0.015f);
                    glutSolidSphere(0.048f, 6, 5);
                glPopMatrix();
            }

            // Inner floral accent ring
            const int innerBlooms = 12;
            const float innerR = 0.115f;
            for (int i = 0; i < innerBlooms; ++i) {
                float a = (i + 0.5f) * (2.0f * kPi / innerBlooms);
                if (style == 0)      glColor3f(0.94f, 0.14f, 0.22f); // Crimson red inner ring
                else if (style == 1) glColor3f(0.98f, 0.95f, 0.88f); // White tuberose inner ring
                else                 glColor3f(0.92f, 0.15f, 0.22f); // Crimson red inner ring
                glPushMatrix();
                    glTranslatef(innerR * std::cos(a), innerR * std::sin(a), 0.025f);
                    glutSolidSphere(0.036f, 6, 5);
                glPopMatrix();
            }

            // Central ceremonial rosette / Bangladesh flag floral medallion for centerpiece style 0
            if (style == 0) {
                glColor3f(0.00f, 0.42f, 0.30f); // Bottle green floral bed
                glPushMatrix();
                    glScalef(1.0f, 1.0f, 0.35f);
                    glutSolidSphere(0.095f, 10, 6);
                glPopMatrix();
                glColor3f(0.95f, 0.16f, 0.24f); // Crimson rose center disc
                glPushMatrix();
                    glTranslatef(0.0f, 0.0f, 0.028f);
                    glScalef(1.0f, 1.0f, 0.38f);
                    glutSolidSphere(0.052f, 8, 6);
                glPopMatrix();
            } else {
                // Festive white & crimson ribbon banner across the center
                drawbox(0.0f, -0.025f, 0.032f, 0.28f, 0.048f, 0.012f, 0.96f, 0.94f, 0.88f);
                drawbox(0.0f, -0.012f, 0.040f, 0.22f, 0.020f, 0.008f, 0.88f, 0.14f, 0.20f);
            }

            // Draping crimson & gold silk ribbon tails hanging from the bottom of the wreath
            glPushMatrix();
                glTranslatef(-0.045f, -0.22f, 0.018f);
                glRotatef(-10.0f, 0.0f, 0.0f, 1.0f);
                drawbox(0.0f, -0.14f, 0.0f, 0.038f, 0.15f, 0.008f, 0.88f, 0.14f, 0.20f);
            glPopMatrix();
            glPushMatrix();
                glTranslatef(0.045f, -0.22f, 0.018f);
                glRotatef(10.0f, 0.0f, 0.0f, 1.0f);
                drawbox(0.0f, -0.14f, 0.0f, 0.038f, 0.15f, 0.008f, 0.96f, 0.74f, 0.14f);
            glPopMatrix();
        glPopMatrix();
    glPopMatrix();
}

// Flat-laid Bengali floral tribute wreath resting directly on the altar bricks
void drawLaidGroundWreath(float x, float baseY, float z, float scale, int style) {
    glPushMatrix();
        glTranslatef(x, baseY, z);
        glScalef(scale, scale, scale);

        const int segs = 14;
        const float rOuter = 0.22f;
        const float rInner = 0.13f;

        // Green foliage ring base
        for (int i = 0; i < segs; ++i) {
            float a = i * (2.0f * kPi / segs);
            glColor3f(0.08f, 0.36f, 0.12f);
            glPushMatrix();
                glTranslatef(rOuter * std::cos(a), 0.025f, rOuter * std::sin(a));
                glScalef(1.15f, 0.45f, 1.15f);
                glutSolidSphere(0.062f, 6, 5);
            glPopMatrix();
        }

        // Dense marigold, crimson rose, and white jasmine blooms on top
        for (int i = 0; i < segs; ++i) {
            float a = (i + 0.5f) * (2.0f * kPi / segs);
            if ((i + style) % 3 == 0)      glColor3f(1.00f, 0.58f, 0.05f); // Marigold orange
            else if ((i + style) % 3 == 1) glColor3f(0.95f, 0.15f, 0.22f); // Crimson rose
            else                           glColor3f(1.00f, 0.82f, 0.12f); // Golden yellow

            glPushMatrix();
                glTranslatef((rOuter - 0.02f) * std::cos(a), 0.052f, (rOuter - 0.02f) * std::sin(a));
                glScalef(1.0f, 0.65f, 1.0f);
                glutSolidSphere(0.046f, 6, 5);
            glPopMatrix();
        }

        // Inner white tuberose flower ring
        for (int i = 0; i < 10; ++i) {
            float a = i * (2.0f * kPi / 10.0f);
            glColor3f(0.97f, 0.96f, 0.91f);
            glPushMatrix();
                glTranslatef(rInner * std::cos(a), 0.048f, rInner * std::sin(a));
                glScalef(1.0f, 0.60f, 1.0f);
                glutSolidSphere(0.032f, 5, 4);
            glPopMatrix();
        }
    glPopMatrix();
}

// Scattered marigold and crimson rose petals across the monument altar floor
void drawScatteredPetals(float baseY) {
    static const float petals[][4] = {
        // x, z, size, colorIndex (0=crimson, 1=orange marigold, 2=yellow marigold, 3=white)
        { -2.4f, 6.95f, 0.055f, 0 }, { -1.9f, 7.25f, 0.045f, 1 }, { -1.5f, 6.75f, 0.050f, 2 },
        { -1.2f, 7.35f, 0.042f, 0 }, { -0.6f, 7.15f, 0.052f, 1 }, { -0.3f, 6.35f, 0.048f, 3 },
        {  0.2f, 7.30f, 0.054f, 0 }, {  0.5f, 6.25f, 0.046f, 2 }, {  0.9f, 7.18f, 0.050f, 1 },
        {  1.3f, 6.80f, 0.044f, 0 }, {  1.7f, 7.32f, 0.052f, 2 }, {  2.2f, 6.90f, 0.046f, 3 },
        {  2.6f, 7.20f, 0.050f, 1 }, { -3.2f, 6.85f, 0.048f, 1 }, { -3.6f, 7.10f, 0.045f, 0 },
        {  3.1f, 6.90f, 0.050f, 2 }, {  3.7f, 7.05f, 0.046f, 0 }, { -0.1f, 5.95f, 0.055f, 0 },
        { -0.9f, 6.10f, 0.048f, 1 }, {  0.9f, 6.12f, 0.048f, 2 }, { -4.4f, 7.00f, 0.045f, 1 },
        {  4.4f, 6.95f, 0.045f, 0 }
    };

    glBegin(GL_QUADS);
    glNormal3f(0.0f, 1.0f, 0.0f);
    for (const auto& p : petals) {
        int c = static_cast<int>(p[3]);
        if (c == 0)      glColor3f(0.92f, 0.14f, 0.22f);
        else if (c == 1) glColor3f(1.00f, 0.56f, 0.05f);
        else if (c == 2) glColor3f(1.00f, 0.80f, 0.12f);
        else             glColor3f(0.96f, 0.95f, 0.90f);

        float s = p[2];
        float px = p[0], pz = p[1];
        glVertex3f(px - s, baseY, pz - s * 0.7f);
        glVertex3f(px - s * 0.6f, baseY, pz + s);
        glVertex3f(px + s, baseY, pz + s * 0.6f);
        glVertex3f(px + s * 0.7f, baseY, pz - s);
    }
    glEnd();
}

// Park bench with brick/stone legs and warm timber slats
void drawBench(float x, float baseY, float z, float yawDeg) {
    glPushMatrix();
        glTranslatef(x, baseY, z);
        glRotatef(yawDeg, 0.0f, 1.0f, 0.0f);

        // Two stone legs
        drawbox(-0.46f, 0.0f, 0.0f, 0.08f, 0.16f, 0.24f, 0.78f, 0.76f, 0.72f);
        drawbox( 0.46f, 0.0f, 0.0f, 0.08f, 0.16f, 0.24f, 0.78f, 0.76f, 0.72f);

        // Timber seat & backrest
        drawbox(0.0f, 0.16f,  0.00f, 1.18f, 0.04f, 0.28f, 0.46f, 0.28f, 0.15f);
        drawbox(0.0f, 0.24f, -0.12f, 1.18f, 0.14f, 0.04f, 0.42f, 0.25f, 0.14f);
    glPopMatrix();
}

// Terracotta & white-stone entrance bridge gate pylon
void drawEntrancePylon(float x, float baseY, float z, float nightFactor) {
    GLuint brickTex = getBrickTexture();
    GLuint stoneTex = getStoneTexture();

    drawTexturedBox(x, baseY,         z, 0.85f, 0.18f, 0.85f, 0.90f, 0.90f, 0.88f, stoneTex, 1.6f);
    drawTexturedBox(x, baseY + 0.18f, z, 0.68f, 1.25f, 0.68f, 0.82f, 0.34f, 0.25f, brickTex, 1.6f);
    drawTexturedBox(x, baseY + 1.43f, z, 0.80f, 0.12f, 0.80f, 0.92f, 0.92f, 0.89f, stoneTex, 1.6f);

    // Subtle top beacon lantern
    glPushAttrib(GL_LIGHTING_BIT);
    GLfloat emissive[] = { 0.95f * nightFactor, 0.70f * nightFactor, 0.26f * nightFactor, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emissive);
    drawbox(x, baseY + 1.55f, z, 0.26f, 0.22f, 0.26f, 0.96f, 0.88f, 0.68f);
    glPopAttrib();
    drawbox(x, baseY + 1.77f, z, 0.34f, 0.05f, 0.34f, 0.26f, 0.23f, 0.21f);
}

// Ground-mounted monument floodlight housing along the front podium rim
void drawFloodlightHousing(float x, float baseY, float z, float nightFactor) {
    drawbox(x, baseY, z, 0.22f, 0.08f, 0.18f, 0.20f, 0.20f, 0.22f);
    glPushAttrib(GL_LIGHTING_BIT);
    GLfloat emissive[] = { 1.0f * nightFactor, 0.78f * nightFactor, 0.36f * nightFactor, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emissive);
    drawbox(x, baseY + 0.08f, z - 0.02f, 0.16f, 0.06f, 0.12f, 0.95f, 0.90f, 0.74f);
    glPopAttrib();
}
} // namespace

void toggleDetails() {
    detailsEnabled = !detailsEnabled;
}

bool areDetailsEnabled() {
    return detailsEnabled;
}

void setDetailsEnabled(bool enabled) {
    detailsEnabled = enabled;
}

void toggleWreaths() {
    wreathsEnabled = !wreathsEnabled;
}

bool areWreathsEnabled() {
    return wreathsEnabled;
}

void setWreathsEnabled(bool enabled) {
    wreathsEnabled = enabled;
}

void drawBengaliWreaths() {
    if (!wreathsEnabled) return;

    // 1. Grand Victory Day centerpiece floral wreath right at the altar base of Wing 0 (Y = 1.20f)
    drawBengaliEaselWreath(0.00f, 1.20f, 5.45f, 0.0f, 1.28f, 0);

    // 2. Semicircular ceremonial arc of 8 traditional Bengali wreaths flanking the monument base
    drawBengaliEaselWreath(-1.35f, 1.20f, 5.72f,  10.0f, 1.08f, 1);
    drawBengaliEaselWreath( 1.35f, 1.20f, 5.72f, -10.0f, 1.08f, 1);

    drawBengaliEaselWreath(-2.75f, 1.20f, 6.18f,  18.0f, 1.04f, 2);
    drawBengaliEaselWreath( 2.75f, 1.20f, 6.18f, -18.0f, 1.04f, 2);

    drawBengaliEaselWreath(-4.15f, 1.20f, 6.45f,  24.0f, 1.00f, 0);
    drawBengaliEaselWreath( 4.15f, 1.20f, 6.45f, -24.0f, 1.00f, 0);

    drawBengaliEaselWreath(-5.55f, 1.20f, 6.65f,  30.0f, 0.96f, 1);
    drawBengaliEaselWreath( 5.55f, 1.20f, 6.65f, -30.0f, 0.96f, 1);

    // 3. Flat-laid ground wreaths resting on the red brick monument terrace
    drawLaidGroundWreath( 0.00f, 1.204f, 6.85f, 1.15f, 0);
    drawLaidGroundWreath(-0.95f, 1.204f, 6.55f, 0.95f, 1);
    drawLaidGroundWreath( 0.95f, 1.204f, 6.55f, 0.95f, 2);
    drawLaidGroundWreath(-2.15f, 1.204f, 6.88f, 0.92f, 2);
    drawLaidGroundWreath( 2.15f, 1.204f, 6.88f, 0.92f, 1);

    // 4. Scattered crimson rose & marigold petals along the altar floor
    drawScatteredPetals(1.208f);

    // 5. Two welcoming ceremonial wreaths at the foot of the monument podium stairs (Y = 0.25f)
    drawBengaliEaselWreath(-5.6f, 0.25f, 11.2f,  16.0f, 1.08f, 0);
    drawBengaliEaselWreath( 5.6f, 0.25f, 11.2f, -16.0f, 1.08f, 0);
}

void drawHedges() {
    const float hedgeH = 0.58f;
    const float hedgeW = 0.72f;
    const float baseY  = 0.14f;

    for (int side = -1; side <= 1; side += 2) {
        float s = static_cast<float>(side);

        // Short rear monument flank hedge
        glPushMatrix();
            glTranslatef(s * 18.70f, 0.0f, -3.2f);
            drawSculptedHedgeRun(baseY, hedgeW, hedgeH, 8.8f);
        glPopMatrix();

        // Laser-straight 45-degree outer hedge along |x| - z = 17.6
        float midX = s * 32.90f;
        float midZ = 15.30f;
        float length = std::sqrt(28.4f * 28.4f + 28.4f * 28.4f);

        glPushMatrix();
            glTranslatef(midX, 0.0f, midZ);
            glRotatef(s * 45.0f, 0.0f, 1.0f, 0.0f);
            drawSculptedHedgeRun(baseY, hedgeW, hedgeH, length);
        glPopMatrix();
    }
}

void drawDetailTreesAndStructures(float nightFactor) {
    if (!detailsEnabled) return;

    // 1. Broadleaf forest & front-corner palm trees
    const std::vector<TreeDef>& trees = getTrees();
    for (const TreeDef& t : trees) {
        if (t.isPalm) drawPalmTree(t);
        else          drawBroadleafTree(t);
    }

    // 2. Monument front floodlight housings
    drawFloodlightHousing(-6.2f, 0.25f, 11.1f, nightFactor);
    drawFloodlightHousing(-2.2f, 0.25f, 11.1f, nightFactor);
    drawFloodlightHousing( 2.2f, 0.25f, 11.1f, nightFactor);
    drawFloodlightHousing( 6.2f, 0.25f, 11.1f, nightFactor);

    // 4. Walkway bollard lights along the central pool promenade & entrance bridge
    for (int side = -1; side <= 1; side += 2) {
        float s = static_cast<float>(side);
        for (int i = 0; i < 6; ++i) {
            float z = 14.5f + i * 5.8f;
            drawBollardLight(s * 8.6f, 0.25f, z, nightFactor);
        }
        // Bridge walkway bollards
        for (int i = 0; i < 5; ++i) {
            float z = 65.0f + i * 6.0f;
            drawBollardLight(s * 6.2f, -0.30f, z, nightFactor);
        }

        // Park benches on the 45-degree corner terraces and south arrival plaza
        drawBench(s * 35.8f, 0.254f, 29.5f, s * -90.0f);
        drawBench(s * 14.0f, -0.30f, 94.5f, 180.0f);

        // Entrance bridge terracotta & stone gate pylons at the south approach
        drawEntrancePylon(s * 7.1f, -0.30f, 91.2f, nightFactor);
    }
}

void resolveEnvironmentCollisions(float& x, float& z, float playerRadius) {
    // Always collide with perimeter hedges
    for (int side = -1; side <= 1; side += 2) {
        float s = static_cast<float>(side);
        pushCircleOutOfSegment(x, z, playerRadius, s * 18.7f, -7.6f, s * 18.7f,  1.1f, 0.40f);
        pushCircleOutOfSegment(x, z, playerRadius, s * 18.7f,  1.1f, s * 47.1f, 29.5f, 0.40f);
    }

    // Collide with upright Bengali ceremonial wreaths when enabled ('0' key)
    if (wreathsEnabled) {
        const float wreathPos[][2] = {
            {  0.00f, 5.45f }, { -1.35f, 5.72f }, {  1.35f, 5.72f },
            { -2.75f, 6.18f }, {  2.75f, 6.18f }, { -4.15f, 6.45f },
            {  4.15f, 6.45f }, { -5.55f, 6.65f }, {  5.55f, 6.65f },
            { -5.60f, 11.2f }, {  5.60f, 11.2f }
        };
        for (const auto& wp : wreathPos) {
            pushCircleOutOfPoint(x, z, wp[0], wp[1], playerRadius + 0.24f);
        }
    }

    if (!detailsEnabled) return;

    // Collide with island trees and entrance pylons when details are enabled
    const std::vector<TreeDef>& trees = getTrees();
    for (const TreeDef& t : trees) {
        if (!t.onIsland) continue;
        pushCircleOutOfPoint(x, z, t.x, t.z, playerRadius + 0.25f);
    }

    pushCircleOutOfPoint(x, z, -7.1f, 91.2f, playerRadius + 0.46f);
    pushCircleOutOfPoint(x, z,  7.1f, 91.2f, playerRadius + 0.46f);
}
