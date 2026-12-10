#include "pool.h"
#include "geometry.h"
#include "textures.h"
#include <GL/freeglut.h>
#include <cmath>

// Water surface height (recessed cleanly below the unified Y = 0.25f plaza)
float waterY = 0.15f;

void drawpool() {
    GLuint stoneTex = getStoneTexture();

    // Deep emerald-slate pool floor (sits at Y = 0.00f inside the plaza cutout)
    drawbox(0.0f, -0.06f, 29.0f, 10.0f, 0.06f, 32.0f, 0.08f, 0.19f, 0.18f);

    // Crisp off-white marble coping rim flush around the Y = 0.25f brick plaza (Photos 1, 2, 3)
    const float rimR = 0.93f, rimG = 0.93f, rimB = 0.91f;
    drawTexturedBox(-5.20f, 0.25f, 29.00f,  0.40f, 0.025f, 32.80f, rimR, rimG, rimB, stoneTex, 2.0f);
    drawTexturedBox( 5.20f, 0.25f, 29.00f,  0.40f, 0.025f, 32.80f, rimR, rimG, rimB, stoneTex, 2.0f);
    drawTexturedBox( 0.00f, 0.25f, 12.80f, 10.80f, 0.025f,  0.40f, rimR, rimG, rimB, stoneTex, 2.0f);
    drawTexturedBox( 0.00f, 0.25f, 45.20f, 10.80f, 0.025f,  0.40f, rimR, rimG, rimB, stoneTex, 2.0f);

    // Inner stone vertical pool walls strictly inside the basin beneath the coping rim
    const float wallR = 0.85f, wallG = 0.85f, wallB = 0.83f;
    drawTexturedBox(-4.96f, 0.00f, 29.00f, 0.08f, 0.25f, 32.00f, wallR, wallG, wallB, stoneTex, 2.0f);
    drawTexturedBox( 4.96f, 0.00f, 29.00f, 0.08f, 0.25f, 32.00f, wallR, wallG, wallB, stoneTex, 2.0f);
    drawTexturedBox( 0.00f, 0.00f, 13.04f, 9.84f, 0.25f,  0.08f, wallR, wallG, wallB, stoneTex, 2.0f);
    drawTexturedBox( 0.00f, 0.00f, 44.96f, 9.84f, 0.25f,  0.08f, wallR, wallG, wallB, stoneTex, 2.0f);
}

void drawwaterMask() {
    // Flat basin quad used strictly to stamp the stencil reflection mask
    glBegin(GL_QUADS);
        glNormal3f(0.0f, 1.0f, 0.0f);
        glVertex3f(-4.93f, waterY, 13.07f);
        glVertex3f(-4.93f, waterY, 44.93f);
        glVertex3f( 4.93f, waterY, 44.93f);
        glVertex3f( 4.93f, waterY, 13.07f);
    glEnd();
}

void drawwater(float animTime) {
    // Subdivided shimmering water surface with animated ripple normals and specular glints
    const float minX = -4.93f, maxX = 4.93f;
    const float minZ = 13.07f, maxZ = 44.93f;
    const int nxCells = 24;
    const int nzCells = 64;

    glPushAttrib(GL_LIGHTING_BIT | GL_COLOR_BUFFER_BIT);
    GLfloat specular[] = { 0.85f, 0.88f, 0.90f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 64.0f);

    auto emitWaterVertex = [&](float x, float z) {
        float w1 = std::sin(x * 2.1f + z * 1.4f - animTime * 2.3f);
        float w2 = std::cos(x * 3.3f - z * 2.0f + animTime * 1.8f);
        float w3 = std::sin((x + z) * 4.5f - animTime * 3.1f);

        float nx = 0.055f * std::cos(x * 2.1f + z * 1.4f - animTime * 2.3f)
                 - 0.045f * std::sin(x * 3.3f - z * 2.0f + animTime * 1.8f)
                 + 0.030f * std::cos((x + z) * 4.5f - animTime * 3.1f);
        float nz = 0.040f * std::cos(x * 2.1f + z * 1.4f - animTime * 2.3f)
                 + 0.035f * std::sin(x * 3.3f - z * 2.0f + animTime * 1.8f)
                 + 0.030f * std::cos((x + z) * 4.5f - animTime * 3.1f);
        float ny = 1.0f;
        float len = std::sqrt(nx * nx + ny * ny + nz * nz);
        nx /= len; ny /= len; nz /= len;

        float shimmer = 0.035f * (w1 + 0.6f * w2 + 0.4f * w3);
        float alpha = 0.36f + shimmer * 0.65f;
        glColor4f(0.13f + shimmer * 0.35f,
                  0.34f + shimmer * 0.55f,
                  0.38f + shimmer * 0.50f,
                  alpha);
        glNormal3f(nx, ny, nz);
        glVertex3f(x, waterY, z);
    };

    for (int iz = 0; iz < nzCells; ++iz) {
        float z0 = minZ + (maxZ - minZ) * (static_cast<float>(iz) / nzCells);
        float z1 = minZ + (maxZ - minZ) * (static_cast<float>(iz + 1) / nzCells);

        glBegin(GL_QUAD_STRIP);
        for (int ix = 0; ix <= nxCells; ++ix) {
            float x = minX + (maxX - minX) * (static_cast<float>(ix) / nxCells);
            emitWaterVertex(x, z0);
            emitWaterVertex(x, z1);
        }
        glEnd();
    }

    glPopAttrib();
}
