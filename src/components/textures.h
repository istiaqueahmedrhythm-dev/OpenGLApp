#pragma once
#include <GL/freeglut.h>

// Generates procedural mipmapped brick, grass, and stone textures once at startup
void initTextures();

// Runtime toggle for procedural textures ('-' key)
void toggleTextures();
bool areTexturesEnabled();
void setTexturesEnabled(bool enabled);

GLuint getBrickTexture();
GLuint getGrassTexture();
GLuint getStoneTexture();

// Draws a world-space UV-tiled textured box (safe state restoration)
void drawTexturedBox(float centerX, float bottomY, float centerZ,
                     float w, float h, float d,
                     float r, float g, float b,
                     GLuint texId, float tileSize = 2.0f);

// Draws a flat horizontal quad at y with world-space UV tiling (optional 45-degree alignment)
void drawTexturedFlatQuad(float x0, float z0, float x1, float z1,
                          float x2, float z2, float x3, float z3,
                          float y, float r, float g, float b,
                          GLuint texId, float tileSize = 2.4f, bool rotateUV45 = false);
