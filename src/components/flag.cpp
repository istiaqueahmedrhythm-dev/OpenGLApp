#include "flag.h"
#include "geometry.h"
#include <GL/freeglut.h>
#include <algorithm>
#include <cmath>
#include <vector>

namespace {
constexpr float kPi = 3.14159265f;
constexpr float kAspect = 5.0f / 3.0f; // 1.00 x 0.60 cloth ratio
constexpr int kFlagCount = 17;

GLuint flagTextures[kFlagCount] = {};
bool flagTexturesReady = false;
// 0: BD, 1: PK, 2: IN, 3: CN, 4: RU, 5: EU, 6: CA, 7: UK, 8: IE, 9: US,
// 10: USSR, 11: Awami League, 12: BNP, 13: Jamaat-e-Islami, 14: CPB,
// 15: Australia, 16: New Zealand
int currentFlagIndex = 0;

struct RGB {
    float r, g, b;
};

GLubyte toByte(float v) {
    v = std::max(0.0f, std::min(1.0f, v));
    return static_cast<GLubyte>(v * 255.0f);
}

// Exact analytic N-pointed star test in aspect-corrected (px, py) space
bool inStarN(float px, float py, float cx, float cy, float outerR,
             int points, float innerRatio, float rotDeg = 0.0f) {
    float dx = px - cx;
    float dy = py - cy;
    float dist = std::sqrt(dx * dx + dy * dy);
    if (dist > outerR) return false;
    if (dist < 1e-6f) return true;

    const float sector = 2.0f * kPi / points;
    const float halfSector = kPi / points;
    const float innerR = outerR * innerRatio;

    float rotRad = rotDeg * (kPi / 180.0f);
    float ang = std::atan2(dy, dx) - (kPi * 0.5f + rotRad);
    float folded = std::fmod(ang + 10.0f * kPi + halfSector, sector);
    if (folded < 0.0f) folded += sector;
    float a = std::fabs(folded - halfSector);

    float sinHalf = std::sin(halfSector);
    float edgeDist = (outerR * innerR * sinHalf) /
                     (innerR * std::sin(halfSector - a) + outerR * std::sin(a));
    return dist <= edgeDist;
}

bool inStar5(float px, float py, float cx, float cy, float outerR, float rotDeg = 0.0f) {
    return inStarN(px, py, cx, cy, outerR, 5, 0.381966f, rotDeg);
}

bool inStar7(float px, float py, float cx, float cy, float outerR, float rotDeg = 0.0f) {
    return inStarN(px, py, cx, cy, outerR, 7, 0.44f, rotDeg);
}

// Reusable Union Jack sampler (used for UK and Australia / New Zealand cantons)
RGB sampleUnionJack(float u, float v) {
    float px = u * kAspect;
    float py = v;
    float cx = 0.5f * kAspect;
    float cy = 0.5f;
    float dx = px - cx;
    float dy = py - cy;

    if (std::fabs(dx) < 0.10f || std::fabs(dy) < 0.10f) return { 0.784f, 0.063f, 0.180f };
    if (std::fabs(dx) < 0.165f || std::fabs(dy) < 0.165f) return { 0.98f, 0.98f, 0.98f };

    float diagLen = std::sqrt(kAspect * kAspect + 1.0f);
    float d1 = (dy * kAspect - dx) / diagLen;
    float d2 = (dy * kAspect + dx) / diagLen;

    bool patrickRed = false;
    if (dx < 0.0f && dy > 0.0f && d2 > 0.0f && d2 < 0.044f) patrickRed = true;
    if (dx > 0.0f && dy < 0.0f && d2 < 0.0f && d2 > -0.044f) patrickRed = true;
    if (dx > 0.0f && dy > 0.0f && d1 > 0.0f && d1 < 0.044f) patrickRed = true;
    if (dx < 0.0f && dy < 0.0f && d1 < 0.0f && d1 > -0.044f) patrickRed = true;
    if (patrickRed) return { 0.784f, 0.063f, 0.180f };

    if (std::fabs(d1) < 0.102f || std::fabs(d2) < 0.102f) return { 0.98f, 0.98f, 0.98f };
    return { 0.004f, 0.129f, 0.412f };
}

// Symmetric right-half polygon test for the 11-point Canadian Maple Leaf
bool inMapleLeaf(float px, float py, float cx, float cy, float scale) {
    float x = std::fabs(px - cx) / scale;
    float y = (py - cy) / scale;
    if (x > 1.05f || y < -1.0f || y > 1.05f) return false;

    // Symmetric right half closed along x = 0
    static const float poly[][2] = {
        { 0.00f, -0.96f }, { 0.038f, -0.96f }, { 0.048f, -0.50f },
        { 0.48f, -0.56f }, { 0.44f,  -0.38f }, { 0.96f,  -0.02f },
        { 0.80f,  0.06f }, { 0.88f,   0.32f }, { 0.58f,   0.26f },
        { 0.52f,  0.42f }, { 0.34f,   0.18f }, { 0.44f,   0.68f },
        { 0.22f,  0.60f }, { 0.00f,   0.98f }
    };
    const int n = sizeof(poly) / sizeof(poly[0]);
    bool inside = false;
    for (int i = 0, j = n - 1; i < n; j = i++) {
        float xi = poly[i][0], yi = poly[i][1];
        float xj = poly[j][0], yj = poly[j][1];
        bool intersect = ((yi > y) != (yj > y)) &&
                         (x < (xj - xi) * (y - yi) / (yj - yi + 1e-9f) + xi);
        if (intersect) inside = !inside;
    }
    return inside;
}

bool inSegment(float px, float py, float ax, float ay, float bx, float by, float halfW) {
    float abx = bx - ax;
    float aby = by - ay;
    float lenSq = abx * abx + aby * aby;
    float t = (lenSq > 1e-8f)
        ? std::max(0.0f, std::min(1.0f, ((px - ax) * abx + (py - ay) * aby) / lenSq))
        : 0.0f;
    float dx = px - (ax + t * abx);
    float dy = py - (ay + t * aby);
    return (dx * dx + dy * dy) <= halfW * halfW;
}

// Analytic Hammer & Sickle emblem in normalized local [-1, 1] space
bool inHammerAndSickle(float px, float py, float cx, float cy, float scale) {
    float lx = (px - cx) / scale;
    float ly = (py - cy) / scale;
    if (std::fabs(lx) > 1.0f || std::fabs(ly) > 1.0f) return false;

    // 1. Hammer handle (upper-left to lower-right)
    if (inSegment(lx, ly, -0.34f, 0.34f, 0.56f, -0.56f, 0.072f)) return true;

    // 2. Hammer head at upper-left tilted +45 degrees
    float hx = lx + 0.34f;
    float hy = ly - 0.34f;
    float rx = (hx + hy) * 0.70710678f;
    float ry = (-hx + hy) * 0.70710678f;
    float maxHalfY = (rx > 0.08f) ? std::max(0.02f, 0.125f * (1.0f - (rx - 0.08f) / 0.28f)) : 0.125f;
    if (rx >= -0.26f && rx <= 0.32f && std::fabs(ry) <= maxHalfY) return true;

    // 3. Sickle handle (lower-left) & collar
    if (inSegment(lx, ly, -0.30f, -0.30f, -0.64f, -0.64f, 0.088f)) return true;
    if (inSegment(lx, ly, -0.16f, -0.24f, -0.34f, -0.34f, 0.058f)) return true;

    // 4. Sickle curved tapered blade (shifted crescent arc sweeping right -> top -> upper-left)
    float odx = lx - 0.02f, ody = ly - 0.08f;
    float idx = lx + 0.08f, idy = ly - 0.02f;
    bool inCrescent = (odx * odx + ody * ody <= 0.62f * 0.62f) &&
                      (idx * idx + idy * idy >= 0.49f * 0.49f);
    if (inCrescent) {
        float ang = std::atan2(ody, odx) * (180.0f / kPi);
        if (ang >= -108.0f && ang <= 138.0f) return true;
    }

    return false;
}

RGB sampleFlagColor(int flagIdx, float u, float v) {
    float px = u * kAspect;
    float py = v;

    switch (flagIdx) {
        case 0: { // Bangladesh
            float dx = px - 0.45f * kAspect;
            float dy = py - 0.50f;
            float r = 0.20f * kAspect;
            if (dx * dx + dy * dy <= r * r) return { 0.96f, 0.16f, 0.25f };
            return { 0.00f, 0.42f, 0.31f };
        }

        case 1: { // Pakistan
            if (u < 0.25f) return { 0.98f, 0.98f, 0.98f };
            float cx = 0.625f * kAspect;
            float cy = 0.50f;
            float dx1 = px - cx, dy1 = py - cy;
            float dx2 = px - (cx + 0.088f), dy2 = py - (cy + 0.068f);
            bool inCrescent = (dx1 * dx1 + dy1 * dy1 <= 0.30f * 0.30f) &&
                              (dx2 * dx2 + dy2 * dy2 >= 0.255f * 0.255f);
            bool inStar = inStar5(px, py, cx + 0.165f, cy + 0.130f, 0.095f, -20.0f);
            if (inCrescent || inStar) return { 0.98f, 0.98f, 0.98f };
            return { 0.004f, 0.255f, 0.110f };
        }

        case 2: { // India
            if (v > 2.0f / 3.0f) return { 1.00f, 0.60f, 0.20f };
            if (v < 1.0f / 3.0f) return { 0.075f, 0.533f, 0.031f };
            float dx = px - 0.5f * kAspect;
            float dy = py - 0.5f;
            float r = std::sqrt(dx * dx + dy * dy);
            if (r <= 0.145f) {
                bool onRim = (r >= 0.120f);
                bool onHub = (r <= 0.024f);
                float ang = std::atan2(dy, dx);
                bool onSpoke = (r <= 0.125f) && (std::fabs(std::sin(12.0f * ang)) * r < 0.0062f);
                if (onRim || onHub || onSpoke) return { 0.00f, 0.00f, 0.50f };
            }
            return { 0.98f, 0.98f, 0.98f };
        }

        case 3: { // China
            float bigX = 0.167f * kAspect;
            float bigY = 0.75f;
            if (inStar5(px, py, bigX, bigY, 0.145f, 0.0f)) {
                return { 1.00f, 0.87f, 0.00f };
            }
            const float smallStars[4][2] = {
                { 0.333f * kAspect, 0.90f },
                { 0.400f * kAspect, 0.80f },
                { 0.400f * kAspect, 0.65f },
                { 0.333f * kAspect, 0.55f }
            };
            for (const auto& s : smallStars) {
                float rotDeg = (std::atan2(bigY - s[1], bigX - s[0]) - kPi * 0.5f) * (180.0f / kPi);
                if (inStar5(px, py, s[0], s[1], 0.052f, rotDeg)) {
                    return { 1.00f, 0.87f, 0.00f };
                }
            }
            return { 0.87f, 0.16f, 0.06f };
        }

        case 4: { // Russia
            if (v > 2.0f / 3.0f) return { 0.97f, 0.97f, 0.98f };
            if (v < 1.0f / 3.0f) return { 0.835f, 0.169f, 0.118f };
            return { 0.00f, 0.224f, 0.651f };
        }

        case 5: { // European Union
            float cx = 0.5f * kAspect;
            float cy = 0.5f;
            const float ringR = 0.333f;
            for (int i = 0; i < 12; ++i) {
                float ang = i * (2.0f * kPi / 12.0f);
                float sx = cx + ringR * std::cos(ang);
                float sy = cy + ringR * std::sin(ang);
                if (inStar5(px, py, sx, sy, 0.062f, 0.0f)) {
                    return { 1.00f, 0.80f, 0.00f };
                }
            }
            return { 0.00f, 0.20f, 0.60f };
        }

        case 6: { // Canada
            if (u < 0.25f || u > 0.75f) return { 0.88f, 0.05f, 0.08f };
            if (inMapleLeaf(px, py, 0.5f * kAspect, 0.49f, 0.38f)) {
                return { 0.88f, 0.05f, 0.08f };
            }
            return { 0.98f, 0.98f, 0.98f };
        }

        case 7: // United Kingdom (Union Jack)
            return sampleUnionJack(u, v);

        case 8: { // Ireland
            if (u < 1.0f / 3.0f) return { 0.086f, 0.608f, 0.384f };
            if (u > 2.0f / 3.0f) return { 1.000f, 0.533f, 0.243f };
            return { 0.98f, 0.98f, 0.98f };
        }

        case 9: { // United States of America
            const float cantonW = 0.40f;
            const float cantonBottom = 6.0f / 13.0f;
            if (u <= cantonW && v >= cantonBottom) {
                // 50 white stars in 9 staggered rows (5 rows of 6 + 4 rows of 5)
                float cwPx = cantonW * kAspect;
                float chPy = 1.0f - cantonBottom;
                for (int row = 0; row < 9; ++row) {
                    bool isSix = (row % 2 == 0);
                    int cols = isSix ? 6 : 5;
                    float sy = cantonBottom + chPy * ((row + 1.0f) / 10.0f);
                    for (int col = 0; col < cols; ++col) {
                        float uFrac = isSix
                            ? (col * 2.0f + 1.0f) / 12.0f
                            : (col * 2.0f + 2.0f) / 12.0f;
                        float sx = cwPx * uFrac;
                        if (inStar5(px, py, sx, sy, 0.024f, 0.0f)) {
                            return { 0.98f, 0.98f, 0.98f };
                        }
                    }
                }
                return { 0.15f, 0.20f, 0.42f };
            }
            int stripe = std::min(12, std::max(0, static_cast<int>(v * 13.0f)));
            if (stripe % 2 == 0) return { 0.70f, 0.13f, 0.20f };
            return { 0.98f, 0.98f, 0.98f };
        }

        case 10: { // Soviet Union (USSR)
            float cx = 0.18f * kAspect;
            float cy = 0.71f;
            if (inHammerAndSickle(px, py, cx, cy, 0.145f)) {
                return { 1.00f, 0.84f, 0.00f };
            }
            // Gold-outlined red 5-pointed star above hammer & sickle
            float starY = 0.895f;
            if (inStar5(px, py, cx, starY, 0.056f, 0.0f)) {
                if (inStar5(px, py, cx, starY, 0.036f, 0.0f)) {
                    return { 0.80f, 0.04f, 0.04f };
                }
                return { 1.00f, 0.84f, 0.00f };
            }
            return { 0.80f, 0.04f, 0.04f };
        }

        case 11: { // Bangladesh Awami League
            if (u < 1.0f / 3.0f) return { 0.86f, 0.10f, 0.14f };
            // Four equidistant crimson-red stars in the upper-right of the green field
            const float starUs[4] = { 0.46f, 0.60f, 0.74f, 0.88f };
            for (float su : starUs) {
                if (inStar5(px, py, su * kAspect, 0.78f, 0.068f, 0.0f)) {
                    return { 0.86f, 0.10f, 0.14f };
                }
            }
            return { 0.00f, 0.42f, 0.28f };
        }

        case 12: { // Bangladesh Nationalist Party (BNP)
            float cx = 0.50f * kAspect;
            float cy = 0.50f;
            float dx = px - cx;
            float dy = py - cy;
            float r = std::sqrt(dx * dx + dy * dy);

            // White star above the golden sheaf of paddy
            if (inStar5(px, py, cx, 0.865f, 0.064f, 0.0f)) {
                return { 0.98f, 0.98f, 0.98f };
            }

            // Golden sheaf of paddy emerging from the gear upward into the red half
            bool inPaddy = false;
            const float stalkAngles[5] = { -26.0f, -13.0f, 0.0f, 13.0f, 26.0f };
            for (int s = 0; s < 5; ++s) {
                float ang = (90.0f + stalkAngles[s]) * (kPi / 180.0f);
                float len = (s == 2) ? 0.30f : ((s == 1 || s == 3) ? 0.27f : 0.23f);
                float bx = cx + std::cos(ang) * len;
                float by = (cy - 0.03f) + std::sin(ang) * len;
                if (inSegment(px, py, cx, cy - 0.03f, bx, by, 0.011f)) {
                    inPaddy = true;
                }
                // Rice grains clustered along upper portion of each stalk
                for (int g = 0; g < 4; ++g) {
                    float t = 0.45f + g * 0.17f;
                    float gx = cx + std::cos(ang) * (len * t);
                    float gy = (cy - 0.03f) + std::sin(ang) * (len * t);
                    float gdx = px - gx, gdy = py - gy;
                    if (gdx * gdx + gdy * gdy <= 0.022f * 0.022f) {
                        inPaddy = true;
                    }
                }
            }
            if (inPaddy) return { 0.98f, 0.78f, 0.12f };

            // Black industrial cogwheel / gear centered on the red/green horizon
            float ang = std::atan2(dy, dx);
            bool inGearRing = (r >= 0.155f && r <= 0.220f);
            bool inGearTooth = (r > 0.220f && r <= 0.262f && std::cos(12.0f * ang) > 0.20f);
            bool inHub = (r <= 0.048f);
            bool inSpoke = (r <= 0.165f && std::fabs(std::sin(3.0f * ang)) * r < 0.014f);
            if (inGearRing || inGearTooth || inHub || inSpoke) {
                return { 0.06f, 0.06f, 0.07f };
            }

            return (v >= 0.50f) ? RGB{ 0.86f, 0.11f, 0.16f } : RGB{ 0.00f, 0.44f, 0.25f };
        }

        case 13: { // Bangladesh Jamaat-e-Islami (green banner with dome & Danripalla balance scale)
            float cx = 0.50f * kAspect;
            float cy = 0.48f;
            float dx = px - cx;
            float dy = py - cy;

            // Balance scale (Danripalla) rendered cleanly in crisp white
            bool inScale = false;
            // Central pillar & triangular pedestal
            if (inSegment(px, py, cx, 0.27f, cx, 0.66f, 0.015f)) inScale = true;
            if (inSegment(px, py, cx - 0.12f, 0.27f, cx + 0.12f, 0.27f, 0.016f)) inScale = true;
            // Horizontal balance beam
            if (inSegment(px, py, cx - 0.27f, 0.61f, cx + 0.27f, 0.61f, 0.014f)) inScale = true;
            // Left & right hanging suspension cords + semicircular weighing pans
            for (int side = -1; side <= 1; side += 2) {
                float sx = cx + side * 0.25f;
                if (inSegment(px, py, sx, 0.61f, sx - 0.075f, 0.42f, 0.008f)) inScale = true;
                if (inSegment(px, py, sx, 0.61f, sx + 0.075f, 0.42f, 0.008f)) inScale = true;
                // Bowl pan
                float pdx = px - sx, pdy = py - 0.42f;
                if (pdy <= 0.0f && (pdx * pdx + pdy * pdy <= 0.088f * 0.088f)) {
                    if (pdy >= -0.025f || (pdx * pdx + pdy * pdy >= 0.056f * 0.056f)) {
                        inScale = true;
                    }
                }
            }
            if (inScale) return { 0.98f, 0.98f, 0.96f };

            // Subtle white dome arch outline framing the balance scale
            bool inDomeArch = (dy >= 0.0f && std::fabs(std::sqrt(dx * dx + dy * dy) - 0.36f) < 0.018f) ||
                              (dy < 0.0f && dy >= -0.26f && std::fabs(std::fabs(dx) - 0.36f) < 0.018f) ||
                              (std::fabs(dy + 0.26f) < 0.018f && std::fabs(dx) <= 0.36f);
            if (inDomeArch) return { 0.94f, 0.96f, 0.94f };

            // Darker emerald interior inside the dome
            bool insideDome = (dy >= 0.0f && (dx * dx + dy * dy) < 0.36f * 0.36f) ||
                              (dy < 0.0f && dy > -0.26f && std::fabs(dx) < 0.36f);
            if (insideDome) return { 0.04f, 0.38f, 0.19f };

            return { 0.12f, 0.56f, 0.28f };
        }

        case 14: { // Communist Party of Bangladesh (CPB) - bold white Hammer & Sickle on red banner
            if (inHammerAndSickle(px, py, 0.50f * kAspect, 0.50f, 0.29f)) {
                return { 0.98f, 0.98f, 0.98f };
            }
            return { 0.84f, 0.06f, 0.08f };
        }

        case 15: { // Australia
            if (u <= 0.50f && v >= 0.50f) {
                return sampleUnionJack(u * 2.0f, (v - 0.50f) * 2.0f);
            }
            // Large 7-pointed Commonwealth Star below canton
            if (inStar7(px, py, 0.25f * kAspect, 0.25f, 0.145f)) {
                return { 0.98f, 0.98f, 0.98f };
            }
            // Southern Cross: four 7-pointed stars + smaller 5-pointed Epsilon Crucis
            const float stars7[4][2] = {
                { 0.750f * kAspect, 0.17f },
                { 0.625f * kAspect, 0.56f },
                { 0.750f * kAspect, 0.83f },
                { 0.860f * kAspect, 0.63f }
            };
            for (const auto& s : stars7) {
                if (inStar7(px, py, s[0], s[1], 0.070f)) {
                    return { 0.98f, 0.98f, 0.98f };
                }
            }
            if (inStar5(px, py, 0.800f * kAspect, 0.45f, 0.042f)) {
                return { 0.98f, 0.98f, 0.98f };
            }
            return { 0.004f, 0.129f, 0.412f };
        }

        case 16: { // New Zealand
            if (u <= 0.50f && v >= 0.50f) {
                return sampleUnionJack(u * 2.0f, (v - 0.50f) * 2.0f);
            }
            // Four crimson-red 5-pointed stars with crisp white fimbriated borders
            const float nzStars[4][4] = {
                // px,                py,    whiteR, redR
                { 0.750f * kAspect, 0.18f, 0.088f, 0.060f }, // Alpha Crucis
                { 0.750f * kAspect, 0.80f, 0.078f, 0.052f }, // Gamma Crucis
                { 0.630f * kAspect, 0.56f, 0.078f, 0.052f }, // Beta Crucis
                { 0.860f * kAspect, 0.62f, 0.068f, 0.045f }  // Delta Crucis
            };
            for (const auto& s : nzStars) {
                if (inStar5(px, py, s[0], s[1], s[2])) {
                    if (inStar5(px, py, s[0], s[1], s[3])) {
                        return { 0.80f, 0.08f, 0.17f };
                    }
                    return { 0.98f, 0.98f, 0.98f };
                }
            }
            return { 0.004f, 0.129f, 0.412f };
        }

        default:
            return { 0.00f, 0.42f, 0.31f };
    }
}

GLuint generateFlagTexture(int flagIdx) {
    const int W = 256;
    const int H = 160;
    std::vector<GLubyte> img(W * H * 3);

    // 2x2 supersampling for crisp anti-aliased stars, circles, crosses, and maple leaf
    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            float rSum = 0.0f, gSum = 0.0f, bSum = 0.0f;
            for (int sy = 0; sy < 2; ++sy) {
                float v = (y + 0.25f + sy * 0.5f) / H;
                for (int sx = 0; sx < 2; ++sx) {
                    float u = (x + 0.25f + sx * 0.5f) / W;
                    RGB c = sampleFlagColor(flagIdx, u, v);
                    rSum += c.r;
                    gSum += c.g;
                    bSum += c.b;
                }
            }
            int idx = (y * W + x) * 3;
            img[idx + 0] = toByte(rSum * 0.25f);
            img[idx + 1] = toByte(gSum * 0.25f);
            img[idx + 2] = toByte(bSum * 0.25f);
        }
    }

    GLuint id = 0;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, W, H, GL_RGB, GL_UNSIGNED_BYTE, img.data());
    glBindTexture(GL_TEXTURE_2D, 0);
    return id;
}

void evalFlagPoint(float u, float v, float startX, float flagBotY, float poleZ,
                   float flagW, float flagH, float animTime,
                   float& outX, float& outY, float& outZ) {
    float amp = 0.095f * std::pow(u, 1.25f);
    float waveZ = amp * (std::sin(u * 7.5f - animTime * 4.8f + v * 1.1f) +
                         0.28f * std::sin(u * 13.5f - animTime * 7.6f - v * 2.2f));

    outX = startX + u * flagW * (1.0f - 0.025f * u);
    outY = flagBotY + v * flagH + 0.014f * u * std::cos(u * 5.0f - animTime * 4.2f);
    outZ = poleZ + waveZ;
}

void evalFlagNormal(float u, float v, float startX, float flagBotY, float poleZ,
                    float flagW, float flagH, float animTime,
                    float& nx, float& ny, float& nz) {
    const float du = 0.01f;
    const float dv = 0.01f;

    float x1, y1, z1, x2, y2, z2;
    evalFlagPoint(u - du, v, startX, flagBotY, poleZ, flagW, flagH, animTime, x1, y1, z1);
    evalFlagPoint(u + du, v, startX, flagBotY, poleZ, flagW, flagH, animTime, x2, y2, z2);
    float tux = x2 - x1, tuy = y2 - y1, tuz = z2 - z1;

    evalFlagPoint(u, v - dv, startX, flagBotY, poleZ, flagW, flagH, animTime, x1, y1, z1);
    evalFlagPoint(u, v + dv, startX, flagBotY, poleZ, flagW, flagH, animTime, x2, y2, z2);
    float tvx = x2 - x1, tvy = y2 - y1, tvz = z2 - z1;

    nx = tuy * tvz - tuz * tvy;
    ny = tuz * tvx - tux * tvz;
    nz = tux * tvy - tuy * tvx;

    float len = std::sqrt(nx * nx + ny * ny + nz * nz);
    if (len > 1e-6f) {
        nx /= len;
        ny /= len;
        nz /= len;
    } else {
        nx = 0.0f; ny = 0.0f; nz = 1.0f;
    }
}
} // namespace

void initFlagTextures() {
    if (flagTexturesReady) return;
    for (int i = 0; i < kFlagCount; ++i) {
        flagTextures[i] = generateFlagTexture(i);
    }
    flagTexturesReady = true;
}

void nextSecretFlag() {
    currentFlagIndex = (currentFlagIndex + 1) % kFlagCount;
}

// Draw Flag on a scaled ceremonial flagpole (~38 ft tall at 1 unit = 10 ft)
void drawflag(float poleX, float baseY, float poleZ, float alpha, float animTime) {
    if (!flagTexturesReady) {
        initFlagTextures();
    }

    float pedestalH = 0.08f;
    float poleHeight = 3.80f;

    // Compact white/light-grey stone pedestal base
    drawbox(poleX, baseY, poleZ, 0.36f, pedestalH, 0.36f, 0.86f, 0.86f, 0.84f);

    // Tapered metallic silver flagpole
    glPushMatrix();
        glColor4f(0.88f, 0.89f, 0.92f, alpha);
        glTranslatef(poleX, baseY + pedestalH, poleZ);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        GLUquadric* quad = gluNewQuadric();
        gluCylinder(quad, 0.032, 0.018, poleHeight, 12, 1);
        gluDeleteQuadric(quad);
    glPopMatrix();

    // Golden finial ball on top
    glPushMatrix();
        glColor4f(0.92f, 0.80f, 0.15f, alpha);
        glTranslatef(poleX, baseY + pedestalH + poleHeight + 0.045f, poleZ);
        glutSolidSphere(0.055f, 12, 12);
    glPopMatrix();

    // Subdivided waving cloth mapped with the active flag texture
    float flagW = 1.00f;
    float flagH = 0.60f;
    float flagTopY = baseY + pedestalH + poleHeight - 0.06f;
    float flagBotY = flagTopY - flagH;
    float startX = poleX + 0.022f;

    const int kCols = 20;
    const int kRows = 10;

    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT | GL_COLOR_BUFFER_BIT);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, flagTextures[currentFlagIndex]);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glColor4f(1.0f, 1.0f, 1.0f, alpha);

    for (int r = 0; r < kRows; ++r) {
        float v0 = static_cast<float>(r) / kRows;
        float v1 = static_cast<float>(r + 1) / kRows;

        glBegin(GL_QUAD_STRIP);
        for (int c = 0; c <= kCols; ++c) {
            float u = static_cast<float>(c) / kCols;
            float x, y, z, nx, ny, nz;

            evalFlagPoint(u, v0, startX, flagBotY, poleZ, flagW, flagH, animTime, x, y, z);
            evalFlagNormal(u, v0, startX, flagBotY, poleZ, flagW, flagH, animTime, nx, ny, nz);
            glNormal3f(nx, ny, nz);
            glTexCoord2f(u, v0);
            glVertex3f(x, y, z);

            evalFlagPoint(u, v1, startX, flagBotY, poleZ, flagW, flagH, animTime, x, y, z);
            evalFlagNormal(u, v1, startX, flagBotY, poleZ, flagW, flagH, animTime, nx, ny, nz);
            glNormal3f(nx, ny, nz);
            glTexCoord2f(u, v1);
            glVertex3f(x, y, z);
        }
        glEnd();
    }

    glPopAttrib();
}
