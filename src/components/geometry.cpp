#include "geometry.h"
#include <GL/freeglut.h>
#include <cmath>

//box drawer
void drawbox(float centerX, float bottomY, float centerZ, float w, float h, float d, float r, float g, float b){
    glPushMatrix();
    glColor3f(r,g,b);
    glTranslatef(centerX,bottomY+h*0.5f,centerZ);
    glScalef(w,h,d);
    glutSolidCube(1.0);
    glPopMatrix();
}

// Calculates and sets the exact lighting normal for a triangle with corners (x1,y1,z1), (x2,y2,z2), (x3,y3,z3)
void setTriangleNormal(float x1, float y1, float z1, float x2, float y2, float z2, float x3, float y3, float z3) {
    // 1. Two edge vectors: U = P2 - P1, V = P3 - P1
    float ux = x2 - x1, uy = y2 - y1, uz = z2 - z1;
    float vx = x3 - x1, vy = y3 - y1, vz = z3 - z1;

    // 2. Cross Product (U x V) gives the perpendicular direction
    float nx = uy * vz - uz * vy;
    float ny = uz * vx - ux * vz;
    float nz = ux * vy - uy * vx;

    // 3. Normalize (divide by length so total length = 1.0f)
    float len = sqrt(nx * nx + ny * ny + nz * nz);
    if (len > 0.0001f) {
        nx /= len; ny /= len; nz /= len;
    }

    glNormal3f(nx, ny, nz);
}
