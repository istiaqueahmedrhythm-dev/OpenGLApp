#pragma once

//box drawer
void drawbox(float centerX, float bottomY, float centerZ, float w, float h, float d, float r, float g, float b);

// Calculates and sets the exact lighting normal for a triangle with corners (x1,y1,z1), (x2,y2,z2), (x3,y3,z3)
void setTriangleNormal(float x1, float y1, float z1, float x2, float y2, float z2, float x3, float y3, float z3);
