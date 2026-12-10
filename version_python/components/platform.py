import math
from OpenGL.GL import (
    GL_ENABLE_BIT,
    GL_MODULATE,
    GL_POLYGON,
    GL_QUADS,
    GL_TEXTURE_2D,
    GL_TEXTURE_BIT,
    GL_TEXTURE_ENV,
    GL_TEXTURE_ENV_MODE,
    glBegin,
    glBindTexture,
    glColor3f,
    glEnable,
    glEnd,
    glNormal3f,
    glPopAttrib,
    glPushAttrib,
    glTexCoord2f,
    glTexEnvi,
    glVertex3f,
)
from components.textures import get_brick_texture


def _draw_beveled_podium_tier(half_w, back_z, side_front_z, front_half_w, front_z,
                              y_bot, y_top, r, g, b, tex_id):
    vx = [-half_w, half_w, half_w, front_half_w, -front_half_w, -half_w]
    vz = [back_z, back_z, side_front_z, front_z, front_z, side_front_z]
    tile = 2.2

    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT)
    if tex_id != 0:
        glEnable(GL_TEXTURE_2D)
        glBindTexture(GL_TEXTURE_2D, tex_id)
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE)

    glColor3f(r, g, b)
    glBegin(GL_POLYGON)
    glNormal3f(0.0, 1.0, 0.0)
    for i in range(5, -1, -1):
        glTexCoord2f(vx[i] / tile, vz[i] / tile)
        glVertex3f(vx[i], y_top, vz[i])
    glEnd()

    glColor3f(r * 0.82, g * 0.82, b * 0.82)
    for i in range(6):
        j = (i + 1) % 6
        dx = vx[j] - vx[i]
        dz = vz[j] - vz[i]
        length = math.sqrt(dx * dx + dz * dz)
        nx = dz / length
        nz = -dx / length
        mx = (vx[i] + vx[j]) * 0.5
        mz = (vz[i] + vz[j]) * 0.5
        if nx * mx + nz * mz < 0.0:
            nx, nz = -nx, -nz

        u_len = length / tile
        v_h = (y_top - y_bot) / tile
        glBegin(GL_QUADS)
        glNormal3f(nx, 0.0, nz)
        glTexCoord2f(0.0, 0.0);   glVertex3f(vx[i], y_bot, vz[i])
        glTexCoord2f(u_len, 0.0); glVertex3f(vx[j], y_bot, vz[j])
        glTexCoord2f(u_len, v_h); glVertex3f(vx[j], y_top, vz[j])
        glTexCoord2f(0.0, v_h);   glVertex3f(vx[i], y_top, vz[i])
        glEnd()

    glPopAttrib()


def drawplatform():
    brick_tex = get_brick_texture()
    base_y = 0.25
    top_y = 1.20
    steps = 14
    step_h = (top_y - base_y) / steps

    for i in range(steps):
        t = i / (steps - 1)
        y_bot = base_y + i * step_h
        y_top = y_bot + step_h

        half_w = 17.6 - t * 2.4
        back_z = -7.3 + t * 0.6
        side_front_z = 6.6 - t * 1.2
        front_half_w = 8.8 - t * 1.4
        front_z = 10.6 - t * 2.8

        shade = 0.90 + 0.10 * t - (i % 2) * 0.03
        _draw_beveled_podium_tier(
            half_w, back_z, side_front_z, front_half_w, front_z,
            y_bot, y_top, 0.86 * shade, 0.37 * shade, 0.27 * shade, brick_tex
        )
