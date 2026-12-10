#include "textures.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace {
GLuint texBrick = 0;
GLuint texGrass = 0;
GLuint texStone = 0;
bool texturesReady = false;
bool texturesEnabled = false;

// Deterministic hash for subtle natural per-pixel and per-brick variation
float hash2i(int x, int y, int seed) {
    unsigned int n = static_cast<unsigned int>(x * 374761393 + y * 668265263 + seed * 1442695041);
    n = (n ^ (n >> 13)) * 1274126177u;
    n = n ^ (n >> 16);
    return static_cast<float>(n & 0xFFFF) / 65535.0f;
}

GLubyte toByte(float v) {
    v = std::max(0.0f, std::min(1.0f, v));
    return static_cast<GLubyte>(v * 255.0f);
}

GLuint uploadMipmappedRGB(int w, int h, const std::vector<GLubyte>& data) {
    GLuint id = 0;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, w, h, GL_RGB, GL_UNSIGNED_BYTE, data.data());
    glBindTexture(GL_TEXTURE_2D, 0);
    return id;
}

void buildBrickTexture() {
    const int W = 128, H = 128;
    std::vector<GLubyte> img(W * H * 3);

    const int brickH = 16; // 8 courses per tile
    const int brickW = 32; // 4 bricks per course

    for (int y = 0; y < H; ++y) {
        int row = y / brickH;
        int ly = y % brickH;
        int offsetX = (row % 2) * (brickW / 2);

        for (int x = 0; x < W; ++x) {
            int sx = (x + offsetX) % W;
            int col = sx / brickW;
            int lx = sx % brickW;

            bool isMortar = (ly <= 1 || lx <= 1);
            bool isPaverJoint = (y == 0 || x == 0); // subtle plaza slab expansion seam

            float base = 0.84f;
            float rMod = 1.0f, gMod = 1.0f, bMod = 1.0f;

            if (isPaverJoint) {
                base = 0.54f;
            } else if (isMortar) {
                base = 0.64f;
                rMod = 0.96f; gMod = 0.94f; bMod = 0.92f;
            } else {
                float brickVar = (hash2i(col, row, 11) - 0.5f) * 0.16f;
                float grain = (hash2i(x, y, 29) - 0.5f) * 0.08f;
                // Slight bevel darkening near brick edges
                float edgeDark = (ly == 2 || ly == brickH - 1 || lx == 2 || lx == brickW - 1) ? -0.05f : 0.0f;
                base = 0.88f + brickVar + grain + edgeDark;
                rMod = 1.02f;
                gMod = 0.96f + brickVar * 0.25f;
                bMod = 0.92f;
            }

            int idx = (y * W + x) * 3;
            img[idx + 0] = toByte(base * rMod);
            img[idx + 1] = toByte(base * gMod);
            img[idx + 2] = toByte(base * bMod);
        }
    }

    texBrick = uploadMipmappedRGB(W, H, img);
}

void buildGrassTexture() {
    const int W = 128, H = 128;
    std::vector<GLubyte> img(W * H * 3);

    for (int y = 0; y < H; ++y) {
        // Subtle alternating mowed lawn stripes
        float stripe = ((y / 32) % 2 == 0) ? 0.035f : -0.035f;
        for (int x = 0; x < W; ++x) {
            float coarse = (hash2i(x / 4, y / 4, 41) - 0.5f) * 0.10f;
            float fine = (hash2i(x, y, 73) - 0.5f) * 0.14f;
            float v = 0.86f + stripe + coarse + fine;

            int idx = (y * W + x) * 3;
            img[idx + 0] = toByte(v * 0.90f);
            img[idx + 1] = toByte(v * 1.04f);
            img[idx + 2] = toByte(v * 0.86f);
        }
    }

    texGrass = uploadMipmappedRGB(W, H, img);
}

void buildStoneTexture() {
    const int W = 64, H = 64;
    std::vector<GLubyte> img(W * H * 3);

    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            float grain = (hash2i(x, y, 97) - 0.5f) * 0.07f;
            float blockSeam = (x == 0 || y == 0) ? -0.10f : 0.0f;
            float v = 0.94f + grain + blockSeam;

            int idx = (y * W + x) * 3;
            img[idx + 0] = toByte(v);
            img[idx + 1] = toByte(v * 0.99f);
            img[idx + 2] = toByte(v * 0.97f);
        }
    }

    texStone = uploadMipmappedRGB(W, H, img);
}
} // namespace

void initTextures() {
    if (texturesReady) return;
    buildBrickTexture();
    buildGrassTexture();
    buildStoneTexture();
    texturesReady = true;
}

void toggleTextures() {
    texturesEnabled = !texturesEnabled;
}

bool areTexturesEnabled() {
    return texturesEnabled;
}

void setTexturesEnabled(bool enabled) {
    texturesEnabled = enabled;
}

GLuint getBrickTexture() { return texturesEnabled ? texBrick : 0; }
GLuint getGrassTexture() { return texturesEnabled ? texGrass : 0; }
GLuint getStoneTexture() { return texturesEnabled ? texStone : 0; }

void drawTexturedBox(float centerX, float bottomY, float centerZ,
                     float w, float h, float d,
                     float r, float g, float b,
                     GLuint texId, float tileSize) {
    float x0 = centerX - w * 0.5f;
    float x1 = centerX + w * 0.5f;
    float y0 = bottomY;
    float y1 = bottomY + h;
    float z0 = centerZ - d * 0.5f;
    float z1 = centerZ + d * 0.5f;

    float uW = w / tileSize;
    float uH = h / tileSize;
    float uD = d / tileSize;

    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT);
    if (texId != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texId);
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    }

    glColor3f(r, g, b);
    glBegin(GL_QUADS);
        // Top (+Y)
        glNormal3f(0.0f, 1.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(x0, y1, z0);
        glTexCoord2f(0.0f, uD);   glVertex3f(x0, y1, z1);
        glTexCoord2f(uW,   uD);   glVertex3f(x1, y1, z1);
        glTexCoord2f(uW,   0.0f); glVertex3f(x1, y1, z0);

        // Bottom (-Y)
        glNormal3f(0.0f, -1.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(x0, y0, z0);
        glTexCoord2f(uW,   0.0f); glVertex3f(x1, y0, z0);
        glTexCoord2f(uW,   uD);   glVertex3f(x1, y0, z1);
        glTexCoord2f(0.0f, uD);   glVertex3f(x0, y0, z1);

        // Front (+Z)
        glNormal3f(0.0f, 0.0f, 1.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(x0, y0, z1);
        glTexCoord2f(uW,   0.0f); glVertex3f(x1, y0, z1);
        glTexCoord2f(uW,   uH);   glVertex3f(x1, y1, z1);
        glTexCoord2f(0.0f, uH);   glVertex3f(x0, y1, z1);

        // Back (-Z)
        glNormal3f(0.0f, 0.0f, -1.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(x1, y0, z0);
        glTexCoord2f(uW,   0.0f); glVertex3f(x0, y0, z0);
        glTexCoord2f(uW,   uH);   glVertex3f(x0, y1, z0);
        glTexCoord2f(0.0f, uH);   glVertex3f(x1, y1, z0);

        // Left (-X)
        glNormal3f(-1.0f, 0.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(x0, y0, z0);
        glTexCoord2f(uD,   0.0f); glVertex3f(x0, y0, z1);
        glTexCoord2f(uD,   uH);   glVertex3f(x0, y1, z1);
        glTexCoord2f(0.0f, uH);   glVertex3f(x0, y1, z0);

        // Right (+X)
        glNormal3f(1.0f, 0.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(x1, y0, z1);
        glTexCoord2f(uD,   0.0f); glVertex3f(x1, y0, z0);
        glTexCoord2f(uD,   uH);   glVertex3f(x1, y1, z0);
        glTexCoord2f(0.0f, uH);   glVertex3f(x1, y1, z1);
    glEnd();

    glPopAttrib();
}

void drawTexturedFlatQuad(float x0, float z0, float x1, float z1,
                          float x2, float z2, float x3, float z3,
                          float y, float r, float g, float b,
                          GLuint texId, float tileSize, bool rotateUV45) {
    auto emitVertex = [&](float x, float z) {
        float u, v;
        if (rotateUV45) {
            constexpr float invSqrt2 = 0.70710678f;
            u = (x + z) * invSqrt2 / tileSize;
            v = (x - z) * invSqrt2 / tileSize;
        } else {
            u = x / tileSize;
            v = z / tileSize;
        }
        glTexCoord2f(u, v);
        glVertex3f(x, y, z);
    };

    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT);
    if (texId != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, texId);
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    }

    glColor3f(r, g, b);
    glBegin(GL_QUADS);
        glNormal3f(0.0f, 1.0f, 0.0f);
        emitVertex(x0, z0);
        emitVertex(x1, z1);
        emitVertex(x2, z2);
        emitVertex(x3, z3);
    glEnd();

    glPopAttrib();
}
