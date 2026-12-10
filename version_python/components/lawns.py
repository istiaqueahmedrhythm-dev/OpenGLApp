import math
from OpenGL.GL import (
    GL_ENABLE_BIT,
    GL_MODULATE,
    GL_QUADS,
    GL_TEXTURE_2D,
    GL_TEXTURE_BIT,
    GL_TEXTURE_ENV,
    GL_TEXTURE_ENV_MODE,
    GL_TRIANGLES,
    glBegin,
    glBindTexture,
    glColor3f,
    glEnable,
    glEnd,
    glNormal3f,
    glPopAttrib,
    glPopMatrix,
    glPushAttrib,
    glPushMatrix,
    glRotatef,
    glScalef,
    glTexCoord2f,
    glTexEnvi,
    glTranslatef,
    glVertex3f,
)
from OpenGL.GLUT import glutSolidSphere
from components.textures import draw_textured_box, get_brick_texture, get_grass_texture


def _draw_diamond_lawn(cx, cz, size):
    brick_tex = get_brick_texture()
    grass_tex = get_grass_texture()

    base_y = 0.25
    rim_w, rim_h = 0.46, 0.15
    step_w, step_h = 0.32, 0.08
    mid_size = size - 2.0 * rim_w
    grass_size = mid_size - 2.0 * step_w

    glPushMatrix()
    glTranslatef(cx, 0.0, cz)
    glRotatef(45.0, 0.0, 1.0, 0.0)

    draw_textured_box(-(size - rim_w) * 0.5, base_y, 0.0, rim_w, rim_h, size, 0.88, 0.38, 0.28, brick_tex, 1.8)
    draw_textured_box( (size - rim_w) * 0.5, base_y, 0.0, rim_w, rim_h, size, 0.88, 0.38, 0.28, brick_tex, 1.8)
    draw_textured_box(0.0, base_y, -(size - rim_w) * 0.5, mid_size, rim_h, rim_w, 0.88, 0.38, 0.28, brick_tex, 1.8)
    draw_textured_box(0.0, base_y,  (size - rim_w) * 0.5, mid_size, rim_h, rim_w, 0.88, 0.38, 0.28, brick_tex, 1.8)

    draw_textured_box(-(mid_size - step_w) * 0.5, base_y, 0.0, step_w, step_h, mid_size, 0.74, 0.30, 0.22, brick_tex, 1.8)
    draw_textured_box( (mid_size - step_w) * 0.5, base_y, 0.0, step_w, step_h, mid_size, 0.74, 0.30, 0.22, brick_tex, 1.8)
    draw_textured_box(0.0, base_y, -(mid_size - step_w) * 0.5, grass_size, step_h, step_w, 0.74, 0.30, 0.22, brick_tex, 1.8)
    draw_textured_box(0.0, base_y,  (mid_size - step_w) * 0.5, grass_size, step_h, step_w, 0.74, 0.30, 0.22, brick_tex, 1.8)

    draw_textured_box(0.0, base_y, 0.0, grass_size, 0.025, grass_size, 0.30, 0.70, 0.16, grass_tex, 3.2)
    glPopMatrix()


def _draw_triangle_rim(ox, oz, ix, iz, base_y, height, r, g, b):
    brick_tex = get_brick_texture()
    cx = (ox[0] + ox[1] + ox[2]) / 3.0
    cz = (oz[0] + oz[1] + oz[2]) / 3.0
    top_y = base_y + height
    tile = 1.8

    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT)
    if brick_tex != 0:
        glEnable(GL_TEXTURE_2D)
        glBindTexture(GL_TEXTURE_2D, brick_tex)
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE)

    glColor3f(r, g, b)
    for i in range(3):
        j = (i + 1) % 3
        dx, dz = ox[j] - ox[i], oz[j] - oz[i]
        length = math.sqrt(dx * dx + dz * dz)
        nx, nz = -dz / length, dx / length
        mid_x = (ox[i] + ox[j]) * 0.5
        mid_z = (oz[i] + oz[j]) * 0.5
        if nx * (mid_x - cx) + nz * (mid_z - cz) < 0.0:
            nx, nz = -nx, -nz

        u_len = length / tile
        v_h = height / tile

        glBegin(GL_QUADS)
        glNormal3f(0.0, 1.0, 0.0)
        glTexCoord2f(ox[i] / tile, oz[i] / tile); glVertex3f(ox[i], top_y, oz[i])
        glTexCoord2f(ox[j] / tile, oz[j] / tile); glVertex3f(ox[j], top_y, oz[j])
        glTexCoord2f(ix[j] / tile, iz[j] / tile); glVertex3f(ix[j], top_y, iz[j])
        glTexCoord2f(ix[i] / tile, iz[i] / tile); glVertex3f(ix[i], top_y, iz[i])

        glNormal3f(nx, 0.0, nz)
        glTexCoord2f(0.0, 0.0);   glVertex3f(ox[i], base_y, oz[i])
        glTexCoord2f(u_len, 0.0); glVertex3f(ox[j], base_y, oz[j])
        glTexCoord2f(u_len, v_h); glVertex3f(ox[j], top_y,  oz[j])
        glTexCoord2f(0.0, v_h);   glVertex3f(ox[i], top_y,  oz[i])

        glNormal3f(-nx, 0.0, -nz)
        glTexCoord2f(0.0, 0.0);   glVertex3f(ix[j], base_y, iz[j])
        glTexCoord2f(u_len, 0.0); glVertex3f(ix[i], base_y, iz[i])
        glTexCoord2f(u_len, v_h); glVertex3f(ix[i], top_y,  iz[i])
        glTexCoord2f(0.0, v_h);   glVertex3f(ix[j], top_y,  iz[j])
        glEnd()

    glPopAttrib()


def _draw_shrub(x, base_y, z):
    glPushMatrix()
    glColor3f(0.11, 0.39, 0.11)
    glTranslatef(x, base_y + 0.36, z)
    glScalef(1.0, 1.15, 1.0)
    glutSolidSphere(0.42, 9, 8)
    glPopMatrix()


def _fill_triangle_inset(side, p0z, p1x_abs, p1z, p2z, d):
    s = float(side)
    x = [s * (10.0 + d), s * (p1x_abs - d * 1.41421), s * (10.0 + d)]
    z = [p0z + d * 2.41421, p1z, p2z - d * 2.41421]
    return x, z


def _draw_triangle_lawn(side, origin_z, cell_step):
    base_y = 0.25
    p0z = origin_z + 1.41421
    p1x_abs = 10.0 + (2.0 * cell_step - 2.0) * 0.70711
    p1z = origin_z + cell_step * 1.41421
    p2z = origin_z + 2.0 * cell_step * 1.41421 - 1.41421

    ox, oz = _fill_triangle_inset(side, p0z, p1x_abs, p1z, p2z, 0.00)
    mx, mz = _fill_triangle_inset(side, p0z, p1x_abs, p1z, p2z, 0.46)
    ix, iz = _fill_triangle_inset(side, p0z, p1x_abs, p1z, p2z, 0.78)
    sx, sz = _fill_triangle_inset(side, p0z, p1x_abs, p1z, p2z, 1.50)

    _draw_triangle_rim(ox, oz, mx, mz, base_y, 0.15, 0.88, 0.38, 0.28)
    _draw_triangle_rim(mx, mz, ix, iz, base_y, 0.08, 0.74, 0.30, 0.22)

    grass_top_y = 0.275
    grass_tex = get_grass_texture()
    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT)
    if grass_tex != 0:
        glEnable(GL_TEXTURE_2D)
        glBindTexture(GL_TEXTURE_2D, grass_tex)
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE)
    glColor3f(0.30, 0.70, 0.16)
    glBegin(GL_TRIANGLES)
    glNormal3f(0.0, 1.0, 0.0)
    for k in range(3):
        glTexCoord2f(ix[k] / 3.5, iz[k] / 3.5)
        glVertex3f(ix[k], grass_top_y, iz[k])
    glEnd()
    glPopAttrib()

    for i in range(8):
        t = i / 7.0
        _draw_shrub(sx[0] + (sx[2] - sx[0]) * t, grass_top_y, sz[0] + (sz[2] - sz[0]) * t)
    for i in range(1, 6):
        t = i / 5.0
        _draw_shrub(sx[0] + (sx[1] - sx[0]) * t, grass_top_y, sz[0] + (sz[1] - sz[0]) * t)
    for i in range(1, 5):
        t = i / 5.0
        _draw_shrub(sx[1] + (sx[2] - sx[1]) * t, grass_top_y, sz[1] + (sz[2] - sz[1]) * t)


def drawlawns():
    cell_step = 9.2
    sq_size = 7.2
    c = cell_step * 0.70711
    origin_z = 29.5 - 2.0 * c
    cells = [(0, -1), (1, -1), (2, -1), (2, 0), (2, 1)]

    for side in (-1, 1):
        s = float(side)
        _draw_triangle_lawn(side, origin_z, cell_step)
        ux, uz = s * 0.70711, 0.70711
        vx, vz = -s * 0.70711, 0.70711
        for cu, cv in cells:
            gu, gv = cu + 0.5, cv + 0.5
            cx = s * 10.0 + (gu * ux + gv * vx) * cell_step
            cz = origin_z + (gu * uz + gv * vz) * cell_step
            _draw_diamond_lawn(cx, cz, sq_size)


def _push_circle_out_of_point(px, pz, sx, sz, min_dist):
    dx, dz = px - sx, pz - sz
    dist_sq = dx * dx + dz * dz
    if dist_sq >= min_dist * min_dist:
        return px, pz
    if dist_sq > 1e-6:
        dist = math.sqrt(dist_sq)
        push = min_dist - dist
        return px + (dx / dist) * push, pz + (dz / dist) * push
    return px + min_dist, pz


def resolve_lawn_shrub_collisions(x, z, player_radius):
    cell_step = 9.2
    c = cell_step * 0.70711
    origin_z = 29.5 - 2.0 * c
    min_dist = player_radius + 0.40

    p0z = origin_z + 1.41421
    p1x_abs = 10.0 + (2.0 * cell_step - 2.0) * 0.70711
    p1z = origin_z + cell_step * 1.41421
    p2z = origin_z + 2.0 * cell_step * 1.41421 - 1.41421

    for side in (-1, 1):
        sx, sz = _fill_triangle_inset(side, p0z, p1x_abs, p1z, p2z, 1.50)
        for i in range(8):
            t = i / 7.0
            x, z = _push_circle_out_of_point(x, z, sx[0] + (sx[2] - sx[0]) * t, sz[0] + (sz[2] - sz[0]) * t, min_dist)
        for i in range(1, 6):
            t = i / 5.0
            x, z = _push_circle_out_of_point(x, z, sx[0] + (sx[1] - sx[0]) * t, sz[0] + (sz[1] - sz[0]) * t, min_dist)
        for i in range(1, 5):
            t = i / 5.0
            x, z = _push_circle_out_of_point(x, z, sx[1] + (sx[2] - sx[1]) * t, sz[1] + (sz[2] - sz[1]) * t, min_dist)
    return x, z
