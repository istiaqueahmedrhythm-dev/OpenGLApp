import math
from OpenGL.GL import (
    GL_BLEND,
    GL_COLOR_BUFFER_BIT,
    GL_DEPTH_BUFFER_BIT,
    GL_ENABLE_BIT,
    GL_FRONT_AND_BACK,
    GL_LIGHTING_BIT,
    GL_MODULATE,
    GL_POLYGON,
    GL_QUADS,
    GL_QUAD_STRIP,
    GL_SHININESS,
    GL_SPECULAR,
    GL_TEXTURE_2D,
    GL_TEXTURE_BIT,
    GL_TEXTURE_ENV,
    GL_TEXTURE_ENV_MODE,
    glBegin,
    glBindTexture,
    glColor3f,
    glColor4f,
    glDepthMask,
    glEnable,
    glEnd,
    glMaterialf,
    glMaterialfv,
    glNormal3f,
    glPopAttrib,
    glPopMatrix,
    glPushAttrib,
    glPushMatrix,
    glRotatef,
    glTexCoord2f,
    glTexEnvi,
    glTranslatef,
    glVertex3f,
)
from OpenGL.GLUT import glutSolidSphere
from components.environment import are_details_enabled
from components.geometry import drawbox, set_triangle_normal
from components.textures import (
    draw_textured_box,
    draw_textured_flat_quad,
    get_brick_texture,
    get_grass_texture,
    get_stone_texture,
)

_PI = 3.14159265


def _draw_sloped_quad(ax, ay, az, bx, by, bz, cx, cy, cz, dx, dy, dz, r, g, b):
    glColor3f(r, g, b)
    glBegin(GL_QUADS)
    set_triangle_normal(ax, ay, az, bx, by, bz, cx, cy, cz)
    glVertex3f(ax, ay, az)
    glVertex3f(bx, by, bz)
    glVertex3f(cx, cy, cz)
    glVertex3f(dx, dy, dz)
    glEnd()


def _draw_vertical_edge(x0, z0, x1, z1, y_bot, y_top, out_sx, out_sz,
                        r, g, b, tex_id, tile_size=2.0):
    dx, dz = x1 - x0, z1 - z0
    length = math.sqrt(dx * dx + dz * dz)
    nx, nz = -dz / length, dx / length
    if nx * out_sx + nz * out_sz < 0.0:
        nx, nz = -nx, -nz

    u_len = length / tile_size
    v_h = (y_top - y_bot) / tile_size

    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT)
    if tex_id != 0:
        glEnable(GL_TEXTURE_2D)
        glBindTexture(GL_TEXTURE_2D, tex_id)
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE)
    glColor3f(r, g, b)
    glBegin(GL_QUADS)
    glNormal3f(nx, 0.0, nz)
    glTexCoord2f(0.0, 0.0);   glVertex3f(x0, y_bot, z0)
    glTexCoord2f(u_len, 0.0); glVertex3f(x1, y_bot, z1)
    glTexCoord2f(u_len, v_h); glVertex3f(x1, y_top, z1)
    glTexCoord2f(0.0, v_h);   glVertex3f(x0, y_top, z0)
    glEnd()
    glPopAttrib()


def _draw_octagon_tier(cx, bottom_y, cz, radius, height, r, g, b, tex_id, tile_size=2.0):
    top_y = bottom_y + height
    vx = [cx + radius * math.cos((i + 0.5) * (2.0 * _PI / 8.0)) for i in range(8)]
    vz = [cz + radius * math.sin((i + 0.5) * (2.0 * _PI / 8.0)) for i in range(8)]

    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT)
    if tex_id != 0:
        glEnable(GL_TEXTURE_2D)
        glBindTexture(GL_TEXTURE_2D, tex_id)
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE)

    glColor3f(r, g, b)
    glBegin(GL_POLYGON)
    glNormal3f(0.0, 1.0, 0.0)
    for i in range(7, -1, -1):
        glTexCoord2f(vx[i] / tile_size, vz[i] / tile_size)
        glVertex3f(vx[i], top_y, vz[i])
    glEnd()

    glColor3f(r * 0.85, g * 0.85, b * 0.85)
    for i in range(8):
        j = (i + 1) % 8
        mx = (vx[i] + vx[j]) * 0.5 - cx
        mz = (vz[i] + vz[j]) * 0.5 - cz
        length = math.sqrt(mx * mx + mz * mz)
        glBegin(GL_QUADS)
        glNormal3f(mx / length, 0.0, mz / length)
        glTexCoord2f(0.0, 0.0); glVertex3f(vx[i], bottom_y, vz[i])
        glTexCoord2f(1.0, 0.0); glVertex3f(vx[j], bottom_y, vz[j])
        glTexCoord2f(1.0, 0.2); glVertex3f(vx[j], top_y, vz[j])
        glTexCoord2f(0.0, 0.2); glVertex3f(vx[i], top_y, vz[i])
        glEnd()

    glPopAttrib()


def _draw_corner_planter_local(lx, lz, size, base_y):
    rim_w = 0.22
    rim_h = 0.11
    inner = size - 2.0 * rim_w
    brick_tex = get_brick_texture()
    grass_tex = get_grass_texture()

    draw_textured_box(lx - (size - rim_w) * 0.5, base_y, lz, rim_w, rim_h, size, 0.86, 0.35, 0.25, brick_tex, 1.6)
    draw_textured_box(lx + (size - rim_w) * 0.5, base_y, lz, rim_w, rim_h, size, 0.86, 0.35, 0.25, brick_tex, 1.6)
    draw_textured_box(lx, base_y, lz - (size - rim_w) * 0.5, inner, rim_h, rim_w, 0.86, 0.35, 0.25, brick_tex, 1.6)
    draw_textured_box(lx, base_y, lz + (size - rim_w) * 0.5, inner, rim_h, rim_w, 0.86, 0.35, 0.25, brick_tex, 1.6)

    draw_textured_box(lx, base_y, lz, inner, 0.025, inner, 0.30, 0.68, 0.18, grass_tex, 2.5)

    glPushMatrix()
    glColor3f(0.11, 0.38, 0.12)
    glTranslatef(lx, base_y + 0.22, lz)
    glutSolidSphere(0.30, 8, 8)
    glPopMatrix()


def _draw_curb_segment(x0, z0, x1, z1, base_y, width, height, r, g, b, tex_id):
    dx, dz = x1 - x0, z1 - z0
    length = math.sqrt(dx * dx + dz * dz)
    angle_deg = math.atan2(dx, dz) * (180.0 / _PI)
    glPushMatrix()
    glTranslatef((x0 + x1) * 0.5, 0.0, (z0 + z1) * 0.5)
    glRotatef(angle_deg, 0.0, 1.0, 0.0)
    draw_textured_box(0.0, base_y, 0.0, width, height, length, r, g, b, tex_id, 1.8)
    glPopMatrix()


def _draw_water_sheet(min_x, max_x, min_z, max_z, y, nx_cells, nz_cells,
                      anim_time, base_r, base_g, base_b, base_alpha):
    sin, cos, sqrt = math.sin, math.cos, math.sqrt
    t1, t2 = anim_time * 1.6, anim_time * 1.2

    def emit(px, pz):
        a1 = px * 0.45 + pz * 0.35 - t1
        a2 = px * 0.72 - pz * 0.55 + t2
        w1, c1 = sin(a1), cos(a1)
        w2, s2 = cos(a2), sin(a2)
        nx = 0.045 * c1
        nz = 0.045 * s2
        inv_len = 1.0 / sqrt(nx * nx + 1.0 + nz * nz)
        shimmer = 0.025 * (w1 + 0.6 * w2)
        glColor4f(base_r + shimmer * 0.4, base_g + shimmer * 0.5,
                  base_b + shimmer * 0.5, base_alpha)
        glNormal3f(nx * inv_len, inv_len, nz * inv_len)
        glVertex3f(px, y, pz)

    for iz in range(nz_cells):
        z0 = min_z + (max_z - min_z) * (iz / nz_cells)
        z1 = min_z + (max_z - min_z) * ((iz + 1) / nz_cells)
        glBegin(GL_QUAD_STRIP)
        for ix in range(nx_cells + 1):
            x = min_x + (max_x - min_x) * (ix / nx_cells)
            emit(x, z0)
            emit(x, z1)
        glEnd()


def drawground():
    brick_tex = get_brick_texture()
    grass_tex = get_grass_texture()
    stone_tex = get_stone_texture()
    show_details = are_details_enabled()

    brick_r, brick_g, brick_b = 0.86, 0.37, 0.27
    edge_r, edge_g, edge_b = 0.70, 0.28, 0.20
    plaza_y = 0.25

    # 1. Surrounding terrain
    if not show_details:
        draw_textured_box(0.0, -0.85, 15.0, 280.0, 0.50, 280.0, 0.24, 0.54, 0.22, grass_tex, 7.0)
    else:
        drawbox(0.0, -1.55, 15.0, 300.0, 0.20, 290.0, 0.06, 0.16, 0.17)
        draw_textured_box(0.0, -1.35, -70.0, 290.0, 0.90, 96.0, 0.22, 0.50, 0.20, grass_tex, 7.0)
        draw_textured_box(-101.0, -1.35, 60.0, 90.0, 0.90, 180.0, 0.22, 0.50, 0.20, grass_tex, 7.0)
        draw_textured_box( 101.0, -1.35, 60.0, 90.0, 0.90, 180.0, 0.22, 0.50, 0.20, grass_tex, 7.0)
        draw_textured_box(0.0, -1.35, 121.0, 112.0, 0.90, 58.0, 0.23, 0.52, 0.21, grass_tex, 7.0)

        _draw_sloped_quad(-56.0, -0.45, -22.0,  56.0, -0.45, -22.0,
                           52.0, -1.15, -18.0, -52.0, -1.15, -18.0, 0.18, 0.44, 0.18)
        _draw_sloped_quad(-56.0, -0.45,  92.0, -56.0, -0.45, -22.0,
                          -52.0, -1.15, -18.0, -52.0, -1.15,  88.0, 0.18, 0.44, 0.18)
        _draw_sloped_quad( 56.0, -0.45, -22.0,  56.0, -0.45,  92.0,
                           52.0, -1.15,  88.0,  52.0, -1.15, -18.0, 0.18, 0.44, 0.18)
        _draw_sloped_quad(-56.0, -0.45,  92.0,  56.0, -0.45,  92.0,
                           52.0, -1.15,  88.0, -52.0, -1.15,  88.0, 0.18, 0.44, 0.18)

    # 2. Unified Y = 0.25 45-degree Diamond Terracotta Plaza with clean central pool cutout
    draw_textured_flat_quad(-5.0, -7.5, -5.0, 13.0, 5.0, 13.0, 5.0, -7.5,
                            plaza_y, brick_r, brick_g, brick_b, brick_tex, 2.4, True)
    draw_textured_flat_quad(-5.0, 45.0, -5.0, 55.5, 5.0, 55.5, 5.0, 45.0,
                            plaza_y, brick_r, brick_g, brick_b, brick_tex, 2.4, True)

    skirt_bot_y = -1.15 if show_details else -0.35

    for side in (-1, 1):
        s = float(side)
        draw_textured_flat_quad(s * 5.0, -7.5, s * 18.3, -7.5, s * 18.3, 9.5, s * 5.0, 9.5,
                                plaza_y, brick_r, brick_g, brick_b, brick_tex, 2.4, True)
        draw_textured_flat_quad(s * 5.0, 9.5, s * 18.3, 9.5, s * 38.3, 29.5, s * 5.0, 29.5,
                                plaza_y, brick_r, brick_g, brick_b, brick_tex, 2.4, True)
        draw_textured_flat_quad(s * 5.0, 29.5, s * 38.3, 29.5, s * 12.3, 55.5, s * 5.0, 55.5,
                                plaza_y, brick_r, brick_g, brick_b, brick_tex, 2.4, True)

        _draw_vertical_edge(s * 18.3, -7.5, s * 18.3,  9.5, -0.35, plaza_y, s,  0.0, edge_r, edge_g, edge_b, brick_tex)
        _draw_vertical_edge(s * 18.3,  9.5, s * 38.3, 29.5, -0.35, plaza_y, s, -1.0, edge_r, edge_g, edge_b, brick_tex)
        _draw_vertical_edge(s * 38.3, 29.5, s * 12.3, 55.5, -0.35, plaza_y, s,  1.0, edge_r, edge_g, edge_b, brick_tex)

        # 3. Parallel rear-diagonal outer green lawn strip
        draw_textured_flat_quad(s * 18.3, 1.1, s * 18.3, 9.5, s * 38.3, 29.5, s * 46.7, 29.5,
                                0.14, 0.30, 0.66, 0.19, grass_tex, 4.5, True)
        _draw_vertical_edge(s * 18.3, 1.1, s * 46.7, 29.5, -0.35, 0.14, s, -1.0, 0.22, 0.48, 0.18, grass_tex, 3.0)

        # 4. 45-degree rotated corner terrace + 3 aligned planters
        glPushMatrix()
        glTranslatef(s * 39.2, 0.0, 29.5)
        glRotatef(s * 45.0, 0.0, 1.0, 0.0)
        draw_textured_box(0.0, -0.35, 0.0, 10.6, 0.604, 10.6, brick_r, brick_g, brick_b, brick_tex, 2.4)
        _draw_corner_planter_local(s * 2.5,  2.5, 1.95, 0.254)
        _draw_corner_planter_local(s * 2.5, -2.1, 1.95, 0.254)
        _draw_corner_planter_local(-s * 2.1, 2.5, 1.95, 0.254)
        glPopMatrix()

        if not show_details:
            _draw_sloped_quad(s * 38.3, 0.05, 29.5, s * 12.3, 0.05, 55.5,
                              s * 14.5, -0.35, 57.7, s * 40.5, -0.35, 29.5, 0.20, 0.48, 0.19)
        else:
            draw_textured_flat_quad(s * 18.3, -7.5, s * 23.0, -12.0, s * 50.5, 29.5, s * 46.7, 29.5,
                                    -0.10, 0.22, 0.52, 0.20, grass_tex, 6.0, True)
            draw_textured_flat_quad(s * 50.5, 29.5, s * 43.0, 29.5, s * 12.3, 55.5, s * 16.5, 61.5,
                                    -0.10, 0.22, 0.52, 0.20, grass_tex, 6.0, True)
            _draw_sloped_quad(s * 23.0, -0.10, -12.0, s * 50.5, -0.10, 29.5,
                              s * 53.0, skirt_bot_y, 29.5, s * 25.5, skirt_bot_y, -14.5, 0.18, 0.44, 0.18)
            _draw_sloped_quad(s * 50.5, -0.10, 29.5, s * 16.5, -0.10, 61.5,
                              s * 18.5, skirt_bot_y, 64.0, s * 53.0, skirt_bot_y, 29.5, 0.18, 0.44, 0.18)

    _draw_vertical_edge(-18.3, -7.5, 18.3, -7.5, -0.35, plaza_y, 0.0, -1.0, edge_r, edge_g, edge_b, brick_tex)
    if show_details:
        draw_textured_flat_quad(-18.3, -7.5, -23.0, -12.0, 23.0, -12.0, 18.3, -7.5,
                                -0.10, 0.22, 0.52, 0.20, grass_tex, 6.0, False)
        _draw_sloped_quad(-23.0, -0.10, -12.0, 23.0, -0.10, -12.0,
                           25.5, skirt_bot_y, -14.5, -25.5, skirt_bot_y, -14.5, 0.18, 0.44, 0.18)
        _draw_sloped_quad(-16.5, -0.10, 61.5, 16.5, -0.10, 61.5,
                           18.5, skirt_bot_y, 64.0, -18.5, skirt_bot_y, 64.0, 0.18, 0.44, 0.18)

    # 5. Front Memorial Forecourt
    for side in (-1, 1):
        s = float(side)
        _draw_curb_segment(s * 5.2, 45.3, s * 10.8, 50.9, plaza_y, 0.42, 0.11, 0.80, 0.32, 0.23, brick_tex)
        _draw_curb_segment(s * 10.8, 50.9, s * 8.6, 53.1, plaza_y, 0.42, 0.11, 0.80, 0.32, 0.23, brick_tex)

    _draw_octagon_tier(0.0, plaza_y,        50.0, 2.30, 0.07,  0.84, 0.35, 0.25, brick_tex, 1.8)
    _draw_octagon_tier(0.0, plaza_y + 0.07, 50.0, 1.75, 0.07,  0.90, 0.39, 0.28, brick_tex, 1.8)
    _draw_octagon_tier(0.0, plaza_y + 0.14, 50.0, 1.48, 0.015, 0.92, 0.91, 0.88, stone_tex, 1.6)

    draw_textured_box(0.0, plaza_y, 54.9, 8.8, 0.03, 0.85, 0.93, 0.93, 0.90, stone_tex, 1.8)
    _draw_curb_segment(-4.3, 54.9, -7.2, 52.0, plaza_y, 0.80, 0.03, 0.93, 0.93, 0.90, stone_tex)
    _draw_curb_segment( 4.3, 54.9,  7.2, 52.0, plaza_y, 0.80, 0.03, 0.93, 0.93, 0.90, stone_tex)

    # 6. Grand Flared Front Entrance Stairs (10 risers)
    for i in range(10):
        t0, t1 = i / 10.0, (i + 1) / 10.0
        y_top = plaza_y - t1 * 0.55
        z0, z1 = 55.5 + t0 * 7.0, 55.5 + t1 * 7.0
        w = 24.6 - t0 * 10.6
        shade = 1.0 - (i % 2) * 0.035
        draw_textured_box(0.0, -0.35, (z0 + z1) * 0.5, w, y_top + 0.35, (z1 - z0) + 0.03,
                          brick_r * shade, brick_g * shade, brick_b * shade, brick_tex, 2.2)

    for side in (-1, 1):
        s = float(side)
        glPushMatrix()
        glTranslatef(s * 14.5, 0.0, 56.8)
        glRotatef(s * -45.0, 0.0, 1.0, 0.0)
        for i in range(8):
            y_top = plaza_y - (i + 1) * (0.55 / 8.0)
            shade = 1.0 - (i % 2) * 0.035
            draw_textured_box(0.0, -0.35, i * 0.42, 7.2, y_top + 0.35, 0.44,
                              brick_r * shade, brick_g * shade, brick_b * shade, brick_tex, 2.2)
        glPopMatrix()

    # 7. Front Entrance Causeway / Bridge with optional Second Reflecting Pool
    if not show_details:
        draw_textured_box(0.0, -0.45, 77.25, 14.0, 0.15, 29.5, brick_r, brick_g, brick_b, brick_tex, 2.4)
    else:
        draw_textured_box( 0.0, -0.55, 66.75, 14.0, 0.25,  8.5, brick_r, brick_g, brick_b, brick_tex, 2.4)
        draw_textured_box( 0.0, -0.55, 87.50, 14.0, 0.25,  9.0, brick_r, brick_g, brick_b, brick_tex, 2.4)
        draw_textured_box(-5.6, -0.55, 77.00,  2.8, 0.25, 12.0, brick_r, brick_g, brick_b, brick_tex, 2.4)
        draw_textured_box( 5.6, -0.55, 77.00,  2.8, 0.25, 12.0, brick_r, brick_g, brick_b, brick_tex, 2.4)

        drawbox(0.0, -0.66, 77.0, 8.4, 0.06, 12.0, 0.07, 0.18, 0.17)
        rim_r, rim_g, rim_b = 0.92, 0.92, 0.89
        draw_textured_box(-4.35, -0.30, 77.00, 0.30, 0.025, 12.60, rim_r, rim_g, rim_b, stone_tex, 2.0)
        draw_textured_box( 4.35, -0.30, 77.00, 0.30, 0.025, 12.60, rim_r, rim_g, rim_b, stone_tex, 2.0)
        draw_textured_box( 0.00, -0.30, 70.85, 9.00, 0.025,  0.30, rim_r, rim_g, rim_b, stone_tex, 2.0)
        draw_textured_box( 0.00, -0.30, 83.15, 9.00, 0.025,  0.30, rim_r, rim_g, rim_b, stone_tex, 2.0)

        wall_r, wall_g, wall_b = 0.84, 0.84, 0.82
        draw_textured_box(-4.16, -0.60, 77.00, 0.08, 0.30, 12.00, wall_r, wall_g, wall_b, stone_tex, 2.0)
        draw_textured_box( 4.16, -0.60, 77.00, 0.08, 0.30, 12.00, wall_r, wall_g, wall_b, stone_tex, 2.0)
        draw_textured_box( 0.00, -0.60, 71.04, 8.24, 0.30,  0.08, wall_r, wall_g, wall_b, stone_tex, 2.0)
        draw_textured_box( 0.00, -0.60, 82.96, 8.24, 0.30,  0.08, wall_r, wall_g, wall_b, stone_tex, 2.0)

        for p in range(3):
            pz = 66.5 + p * 10.5
            draw_textured_box(-6.1, -1.35, pz, 1.2, 0.82, 1.5, edge_r * 0.8, edge_g * 0.8, edge_b * 0.8, brick_tex, 1.8)
            draw_textured_box( 6.1, -1.35, pz, 1.2, 0.82, 1.5, edge_r * 0.8, edge_g * 0.8, edge_b * 0.8, brick_tex, 1.8)

    draw_textured_box(-6.82, -0.30, 77.25, 0.36, 0.14, 29.5, edge_r, edge_g, edge_b, brick_tex, 1.8)
    draw_textured_box( 6.82, -0.30, 77.25, 0.36, 0.14, 29.5, edge_r, edge_g, edge_b, brick_tex, 1.8)

    draw_textured_box(  0.0, -0.45,  98.0, 44.0, 0.15, 12.0, brick_r, brick_g, brick_b, brick_tex, 2.4)
    draw_textured_box(  0.0, -0.45, 117.5, 12.0, 0.15, 27.0, brick_r, brick_g, brick_b, brick_tex, 2.4)
    draw_textured_box(-35.0, -0.45,  96.0, 26.0, 0.15,  4.0, brick_r, brick_g, brick_b, brick_tex, 2.4)
    draw_textured_box( 35.0, -0.45,  96.0, 26.0, 0.15,  4.0, brick_r, brick_g, brick_b, brick_tex, 2.4)


def draw_detail_water(anim_time):
    if not are_details_enabled():
        return

    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_LIGHTING_BIT | GL_COLOR_BUFFER_BIT)
    glEnable(GL_BLEND)
    glDepthMask(False)
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, [0.78, 0.82, 0.85, 1.0])
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 52.0)

    _draw_water_sheet(-125.0, 125.0, -95.0, 130.0, -0.95, 20, 20, anim_time, 0.13, 0.34, 0.35, 0.80)
    _draw_water_sheet(-4.13, 4.13, 71.07, 82.93, -0.40, 8, 12, anim_time, 0.13, 0.35, 0.38, 0.68)

    glPopAttrib()
