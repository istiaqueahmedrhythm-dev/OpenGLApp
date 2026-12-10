#include "lawns.h"
#include "geometry.h"
#include "textures.h"
#include <GL/freeglut.h>
#include <cmath>

// Draws a single 45-degree rotated diamond sunken lawn with a 2-tier textured brick border (Photo 3)
void drawdiamondlawn(float cx, float cz, float size) {
    GLuint brickTex = getBrickTexture();
    GLuint grassTex = getGrassTexture();

    float baseY = 0.25f;  // Flush with unified diamond plaza
    float rimW  = 0.46f, rimH  = 0.15f; // Low sitting-height brick curb (top 0.40)
    float stepW = 0.32f, stepH = 0.08f; // Inner brick step (top 0.33)
    float midSize = size - 2.0f * rimW;
    float grassSize = midSize - 2.0f * stepW;

    glPushMatrix();
        glTranslatef(cx, 0.0f, cz);
        glRotatef(45.0f, 0.0f, 1.0f, 0.0f);

        // Outer raised brick rim (4 non-overlapping curbs)
        drawTexturedBox(-(size - rimW) * 0.5f, baseY, 0.0f, rimW, rimH, size,    0.88f, 0.38f, 0.28f, brickTex, 1.8f);
        drawTexturedBox( (size - rimW) * 0.5f, baseY, 0.0f, rimW, rimH, size,    0.88f, 0.38f, 0.28f, brickTex, 1.8f);
        drawTexturedBox(0.0f, baseY, -(size - rimW) * 0.5f, midSize, rimH, rimW, 0.88f, 0.38f, 0.28f, brickTex, 1.8f);
        drawTexturedBox(0.0f, baseY,  (size - rimW) * 0.5f, midSize, rimH, rimW, 0.88f, 0.38f, 0.28f, brickTex, 1.8f);

        // Inner lower brick step
        drawTexturedBox(-(midSize - stepW) * 0.5f, baseY, 0.0f, stepW, stepH, midSize,    0.74f, 0.30f, 0.22f, brickTex, 1.8f);
        drawTexturedBox( (midSize - stepW) * 0.5f, baseY, 0.0f, stepW, stepH, midSize,    0.74f, 0.30f, 0.22f, brickTex, 1.8f);
        drawTexturedBox(0.0f, baseY, -(midSize - stepW) * 0.5f, grassSize, stepH, stepW,  0.74f, 0.30f, 0.22f, brickTex, 1.8f);
        drawTexturedBox(0.0f, baseY,  (midSize - stepW) * 0.5f, grassSize, stepH, stepW,  0.74f, 0.30f, 0.22f, brickTex, 1.8f);

        // Recessed bright-green mowed grass bed (top 0.275, cleanly above plaza 0.25)
        drawTexturedBox(0.0f, baseY, 0.0f, grassSize, 0.025f, grassSize, 0.30f, 0.70f, 0.16f, grassTex, 3.2f);
    glPopMatrix();
}

// Draws a closed textured triangular brick curb between outer (ox, oz) and inner (ix, iz) vertices
void drawtrianglerim(float ox[3], float oz[3], float ix[3], float iz[3],
                     float baseY, float height, float r, float g, float b) {
    GLuint brickTex = getBrickTexture();
    float cx = (ox[0] + ox[1] + ox[2]) / 3.0f;
    float cz = (oz[0] + oz[1] + oz[2]) / 3.0f;
    float topY = baseY + height;
    const float tile = 1.8f;

    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT);
    if (brickTex != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, brickTex);
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    }

    glColor3f(r, g, b);
    for (int i = 0; i < 3; ++i) {
        int j = (i + 1) % 3;
        float dx = ox[j] - ox[i];
        float dz = oz[j] - oz[i];
        float len = sqrt(dx * dx + dz * dz);
        float nx = -dz / len;
        float nz =  dx / len;

        // Ensure normal points outward from triangle centroid
        float midX = (ox[i] + ox[j]) * 0.5f;
        float midZ = (oz[i] + oz[j]) * 0.5f;
        if (nx * (midX - cx) + nz * (midZ - cz) < 0.0f) {
            nx = -nx;
            nz = -nz;
        }

        float uLen = len / tile;
        float vH = height / tile;

        glBegin(GL_QUADS);
            // Top face
            glNormal3f(0.0f, 1.0f, 0.0f);
            glTexCoord2f(ox[i] / tile, oz[i] / tile); glVertex3f(ox[i], topY, oz[i]);
            glTexCoord2f(ox[j] / tile, oz[j] / tile); glVertex3f(ox[j], topY, oz[j]);
            glTexCoord2f(ix[j] / tile, iz[j] / tile); glVertex3f(ix[j], topY, iz[j]);
            glTexCoord2f(ix[i] / tile, iz[i] / tile); glVertex3f(ix[i], topY, iz[i]);

            // Outer vertical face
            glNormal3f(nx, 0.0f, nz);
            glTexCoord2f(0.0f, 0.0f); glVertex3f(ox[i], baseY, oz[i]);
            glTexCoord2f(uLen, 0.0f); glVertex3f(ox[j], baseY, oz[j]);
            glTexCoord2f(uLen, vH);   glVertex3f(ox[j], topY,  oz[j]);
            glTexCoord2f(0.0f, vH);   glVertex3f(ox[i], topY,  oz[i]);

            // Inner vertical face
            glNormal3f(-nx, 0.0f, -nz);
            glTexCoord2f(0.0f, 0.0f); glVertex3f(ix[j], baseY, iz[j]);
            glTexCoord2f(uLen, 0.0f); glVertex3f(ix[i], baseY, iz[i]);
            glTexCoord2f(uLen, vH);   glVertex3f(ix[i], topY,  iz[i]);
            glTexCoord2f(0.0f, vH);   glVertex3f(ix[j], topY,  iz[j]);
        glEnd();
    }

    glPopAttrib();
}

// Draws a round trimmed garden shrub sitting on baseY
void drawshrub(float x, float baseY, float z) {
    glPushMatrix();
        glColor3f(0.11f, 0.39f, 0.11f);
        glTranslatef(x, baseY + 0.36f, z);
        glScalef(1.0f, 1.15f, 1.0f);
        glutSolidSphere(0.42f, 10, 10);
    glPopMatrix();
}

// Computes exact mitered inset vertices for the 45-45-90 right-triangle lawn
void filltriangleinset(int side, float p0z, float p1xAbs, float p1z, float p2z, float d, float x[3], float z[3]) {
    float s = (float)side;
    x[0] = s * (10.0f + d);
    z[0] = p0z + d * 2.41421f;
    x[1] = s * (p1xAbs - d * 1.41421f);
    z[1] = p1z;
    x[2] = s * (10.0f + d);
    z[2] = p2z - d * 2.41421f;
}

// Draws one inner 45-45-90 triangular sunken lawn with stepped brick borders and perimeter shrubs
void drawtrianglelawn(int side, float originZ, float cellStep) {
    float baseY = 0.25f;
    float p0z = originZ + 1.41421f;
    float p1xAbs = 10.0f + (2.0f * cellStep - 2.0f) * 0.70711f;
    float p1z = originZ + cellStep * 1.41421f;
    float p2z = originZ + 2.0f * cellStep * 1.41421f - 1.41421f;

    float ox[3], oz[3], mx[3], mz[3], ix[3], iz[3], sx[3], sz[3];
    filltriangleinset(side, p0z, p1xAbs, p1z, p2z, 0.00f, ox, oz);
    filltriangleinset(side, p0z, p1xAbs, p1z, p2z, 0.46f, mx, mz);
    filltriangleinset(side, p0z, p1xAbs, p1z, p2z, 0.78f, ix, iz);
    filltriangleinset(side, p0z, p1xAbs, p1z, p2z, 1.50f, sx, sz);

    // 2-tier stepped textured brick border
    drawtrianglerim(ox, oz, mx, mz, baseY, 0.15f, 0.88f, 0.38f, 0.28f);
    drawtrianglerim(mx, mz, ix, iz, baseY, 0.08f, 0.74f, 0.30f, 0.22f);

    // Recessed bright-green mowed grass triangle (top at 0.275, cleanly above 0.25 plaza)
    float grassTopY = 0.275f;
    GLuint grassTex = getGrassTexture();
    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT);
    if (grassTex != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, grassTex);
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    }
    glColor3f(0.30f, 0.70f, 0.16f);
    glBegin(GL_TRIANGLES);
        glNormal3f(0.0f, 1.0f, 0.0f);
        glTexCoord2f(ix[0] / 3.5f, iz[0] / 3.5f); glVertex3f(ix[0], grassTopY, iz[0]);
        glTexCoord2f(ix[1] / 3.5f, iz[1] / 3.5f); glVertex3f(ix[1], grassTopY, iz[1]);
        glTexCoord2f(ix[2] / 3.5f, iz[2] / 3.5f); glVertex3f(ix[2], grassTopY, iz[2]);
    glEnd();
    glPopAttrib();

    // Uniformly spaced trimmed shrubs along all 3 edges of the inset shrub triangle
    for (int i = 0; i <= 7; ++i) {
        float t = i / 7.0f;
        drawshrub(sx[0] + (sx[2] - sx[0]) * t, grassTopY, sz[0] + (sz[2] - sz[0]) * t);
    }
    for (int i = 1; i <= 5; ++i) {
        float t = i / 5.0f;
        drawshrub(sx[0] + (sx[1] - sx[0]) * t, grassTopY, sz[0] + (sz[1] - sz[0]) * t);
    }
    for (int i = 1; i <= 4; ++i) {
        float t = i / 5.0f;
        drawshrub(sx[1] + (sx[2] - sx[1]) * t, grassTopY, sz[1] + (sz[2] - sz[1]) * t);
    }
}

void drawlawns() {
    float cellStep = 9.2f;
    float sqSize = 7.2f;
    float c = cellStep * 0.70711f;
    float originZ = 29.5f - 2.0f * c;

    // 5 chevron diamond cells around each 2x2 inner triangle
    int cells[5][2] = { {0, -1}, {1, -1}, {2, -1}, {2, 0}, {2, 1} };

    for (int side = -1; side <= 1; side += 2) {
        float s = (float)side;
        drawtrianglelawn(side, originZ, cellStep);

        float ux =  s * 0.70711f, uz = 0.70711f;
        float vx = -s * 0.70711f, vz = 0.70711f;

        for (int k = 0; k < 5; ++k) {
            float gu = cells[k][0] + 0.5f;
            float gv = cells[k][1] + 0.5f;
            float cx = s * 10.0f + (gu * ux + gv * vx) * cellStep;
            float cz = originZ + (gu * uz + gv * vz) * cellStep;
            drawdiamondlawn(cx, cz, sqSize);
        }
    }
}

namespace {
void pushCircleOutOfPoint(float& px, float& pz, float sx, float sz, float minDist) {
    float dx = px - sx;
    float dz = pz - sz;
    float distSq = dx * dx + dz * dz;
    if (distSq >= minDist * minDist) return;

    if (distSq > 1e-6f) {
        float dist = sqrt(distSq);
        float push = minDist - dist;
        px += (dx / dist) * push;
        pz += (dz / dist) * push;
    } else {
        px += minDist;
    }
}
} // namespace

void resolveLawnShrubCollisions(float& x, float& z, float playerRadius) {
    float cellStep = 9.2f;
    float c = cellStep * 0.70711f;
    float originZ = 29.5f - 2.0f * c;
    float minDist = playerRadius + 0.40f;

    float p0z = originZ + 1.41421f;
    float p1xAbs = 10.0f + (2.0f * cellStep - 2.0f) * 0.70711f;
    float p1z = originZ + cellStep * 1.41421f;
    float p2z = originZ + 2.0f * cellStep * 1.41421f - 1.41421f;

    for (int side = -1; side <= 1; side += 2) {
        float sx[3], sz[3];
        filltriangleinset(side, p0z, p1xAbs, p1z, p2z, 1.50f, sx, sz);

        for (int i = 0; i <= 7; ++i) {
            float t = i / 7.0f;
            pushCircleOutOfPoint(x, z, sx[0] + (sx[2] - sx[0]) * t, sz[0] + (sz[2] - sz[0]) * t, minDist);
        }
        for (int i = 1; i <= 5; ++i) {
            float t = i / 5.0f;
            pushCircleOutOfPoint(x, z, sx[0] + (sx[1] - sx[0]) * t, sz[0] + (sz[1] - sz[0]) * t, minDist);
        }
        for (int i = 1; i <= 4; ++i) {
            float t = i / 5.0f;
            pushCircleOutOfPoint(x, z, sx[1] + (sx[2] - sx[1]) * t, sz[1] + (sz[2] - sz[1]) * t, minDist);
        }
    }
}
