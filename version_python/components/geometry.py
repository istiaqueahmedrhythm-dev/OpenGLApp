import math
from OpenGL.GL import (
    glColor3f,
    glNormal3f,
    glPopMatrix,
    glPushMatrix,
    glScalef,
    glTranslatef,
)
from OpenGL.GLUT import glutSolidCube


def drawbox(center_x, bottom_y, center_z, w, h, d, r, g, b):
    glPushMatrix()
    glColor3f(r, g, b)
    glTranslatef(center_x, bottom_y + h * 0.5, center_z)
    glScalef(w, h, d)
    glutSolidCube(1.0)
    glPopMatrix()


def set_triangle_normal(x1, y1, z1, x2, y2, z2, x3, y3, z3):
    ux, uy, uz = x2 - x1, y2 - y1, z2 - z1
    vx, vy, vz = x3 - x1, y3 - y1, z3 - z1

    nx = uy * vz - uz * vy
    ny = uz * vx - ux * vz
    nz = ux * vy - uy * vx

    length = math.sqrt(nx * nx + ny * ny + nz * nz)
    if length > 0.0001:
        nx /= length
        ny /= length
        nz /= length

    glNormal3f(nx, ny, nz)
