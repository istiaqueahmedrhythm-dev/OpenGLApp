import math
from OpenGL.GL import (
    GL_COLOR_BUFFER_BIT,
    GL_FRONT_AND_BACK,
    GL_LIGHTING_BIT,
    GL_QUADS,
    GL_QUAD_STRIP,
    GL_SHININESS,
    GL_SPECULAR,
    glBegin,
    glColor4f,
    glEnd,
    glMaterialf,
    glMaterialfv,
    glNormal3f,
    glPopAttrib,
    glPushAttrib,
    glVertex3f,
)
from components.geometry import drawbox
from components.textures import draw_textured_box, get_stone_texture

# Water surface height recessed cleanly below the unified Y = 0.25 plaza
water_y = 0.15


def drawpool():
    stone_tex = get_stone_texture()

    # Deep emerald-slate pool floor
    drawbox(0.0, -0.06, 29.0, 10.0, 0.06, 32.0, 0.08, 0.19, 0.18)

    # Off-white marble coping rim flush around the Y = 0.25 brick plaza
    rim_r, rim_g, rim_b = 0.93, 0.93, 0.91
    draw_textured_box(-5.20, 0.25, 29.00, 0.40, 0.025, 32.80, rim_r, rim_g, rim_b, stone_tex, 2.0)
    draw_textured_box( 5.20, 0.25, 29.00, 0.40, 0.025, 32.80, rim_r, rim_g, rim_b, stone_tex, 2.0)
    draw_textured_box( 0.00, 0.25, 12.80, 10.80, 0.025, 0.40, rim_r, rim_g, rim_b, stone_tex, 2.0)
    draw_textured_box( 0.00, 0.25, 45.20, 10.80, 0.025, 0.40, rim_r, rim_g, rim_b, stone_tex, 2.0)

    # Inner stone basin walls strictly inside the pool beneath the coping rim
    wall_r, wall_g, wall_b = 0.85, 0.85, 0.83
    draw_textured_box(-4.96, 0.00, 29.00, 0.08, 0.25, 32.00, wall_r, wall_g, wall_b, stone_tex, 2.0)
    draw_textured_box( 4.96, 0.00, 29.00, 0.08, 0.25, 32.00, wall_r, wall_g, wall_b, stone_tex, 2.0)
    draw_textured_box( 0.00, 0.00, 13.04, 9.84, 0.25, 0.08, wall_r, wall_g, wall_b, stone_tex, 2.0)
    draw_textured_box( 0.00, 0.00, 44.96, 9.84, 0.25, 0.08, wall_r, wall_g, wall_b, stone_tex, 2.0)


def drawwater_mask():
    glBegin(GL_QUADS)
    glNormal3f(0.0, 1.0, 0.0)
    glVertex3f(-4.93, water_y, 13.07)
    glVertex3f(-4.93, water_y, 44.93)
    glVertex3f( 4.93, water_y, 44.93)
    glVertex3f( 4.93, water_y, 13.07)
    glEnd()


def drawwater(anim_time=0.0):
    min_x, max_x = -4.93, 4.93
    min_z, max_z = 13.07, 44.93
    nx_cells = 14
    nz_cells = 32

    glPushAttrib(GL_LIGHTING_BIT | GL_COLOR_BUFFER_BIT)
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, [0.85, 0.88, 0.90, 1.0])
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 64.0)

    sin = math.sin
    cos = math.cos
    sqrt = math.sqrt
    t1 = anim_time * 2.3
    t2 = anim_time * 1.8
    t3 = anim_time * 3.1

    def emit(x, z):
        a1 = x * 2.1 + z * 1.4 - t1
        a2 = x * 3.3 - z * 2.0 + t2
        a3 = (x + z) * 4.5 - t3
        w1, c1 = sin(a1), cos(a1)
        w2, s2 = cos(a2), sin(a2)
        w3, c3 = sin(a3), cos(a3)

        nx = 0.055 * c1 - 0.045 * s2 + 0.030 * c3
        nz = 0.040 * c1 + 0.035 * s2 + 0.030 * c3
        inv_len = 1.0 / sqrt(nx * nx + 1.0 + nz * nz)

        shimmer = 0.035 * (w1 + 0.6 * w2 + 0.4 * w3)
        glColor4f(0.13 + shimmer * 0.35, 0.34 + shimmer * 0.55,
                  0.38 + shimmer * 0.50, 0.36 + shimmer * 0.65)
        glNormal3f(nx * inv_len, inv_len, nz * inv_len)
        glVertex3f(x, water_y, z)

    for iz in range(nz_cells):
        z0 = min_z + (max_z - min_z) * (iz / nz_cells)
        z1 = min_z + (max_z - min_z) * ((iz + 1) / nz_cells)
        glBegin(GL_QUAD_STRIP)
        for ix in range(nx_cells + 1):
            x = min_x + (max_x - min_x) * (ix / nx_cells)
            emit(x, z0)
            emit(x, z1)
        glEnd()

    glPopAttrib()
