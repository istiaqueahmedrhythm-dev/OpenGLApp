import math
from OpenGL.GL import (
    GL_EMISSION,
    GL_FRONT_AND_BACK,
    GL_LIGHTING_BIT,
    GL_QUADS,
    glBegin,
    glColor3f,
    glEnd,
    glMaterialfv,
    glNormal3f,
    glPopAttrib,
    glPopMatrix,
    glPushAttrib,
    glPushMatrix,
    glRotatef,
    glScalef,
    glTranslatef,
    glVertex3f,
)
from OpenGL.GLUT import glutSolidSphere
from components.geometry import drawbox
from components.textures import draw_textured_box, get_brick_texture, get_stone_texture

_PI = 3.14159265
_details_enabled = False   # Off by default; toggled with '='
_wreaths_enabled = False   # Off by default; toggled with '0'
_trees_cache = None

_PETALS = [
    (-2.4, 6.95, 0.055, 0), (-1.9, 7.25, 0.045, 1), (-1.5, 6.75, 0.050, 2),
    (-1.2, 7.35, 0.042, 0), (-0.6, 7.15, 0.052, 1), (-0.3, 6.35, 0.048, 3),
    ( 0.2, 7.30, 0.054, 0), ( 0.5, 6.25, 0.046, 2), ( 0.9, 7.18, 0.050, 1),
    ( 1.3, 6.80, 0.044, 0), ( 1.7, 7.32, 0.052, 2), ( 2.2, 6.90, 0.046, 3),
    ( 2.6, 7.20, 0.050, 1), (-3.2, 6.85, 0.048, 1), (-3.6, 7.10, 0.045, 0),
    ( 3.1, 6.90, 0.050, 2), ( 3.7, 7.05, 0.046, 0), (-0.1, 5.95, 0.055, 0),
    (-0.9, 6.10, 0.048, 1), ( 0.9, 6.12, 0.048, 2), (-4.4, 7.00, 0.045, 1),
    ( 4.4, 6.95, 0.045, 0),
]


def _get_trees():
    global _trees_cache
    if _trees_cache is not None:
        return _trees_cache
    trees = []

    # 1. Forest backdrop behind monument
    for i in range(24):
        x = -66.0 + i * 5.7 + ((i % 3) - 1) * 1.1
        z1 = -26.5 - (i % 4) * 2.2
        s1 = 1.15 + (i % 5) * 0.24
        trees.append((x, -0.45, z1, s1, 0.86 + (i % 3) * 0.09, False, False))
        if i % 2 == 0:
            z2 = -37.5 - ((i + 1) % 3) * 3.0
            s2 = 1.45 + (i % 4) * 0.28
            trees.append((x + 2.4, -0.45, z2, s2, 0.78 + (i % 4) * 0.08, False, False))

    # 2. West & East outer lake banks
    for i in range(15):
        z = -18.0 + i * 7.8
        for side in (-1, 1):
            x1 = side * (59.5 + (i % 3) * 3.2)
            s1 = 1.20 + (i % 4) * 0.25
            trees.append((x1, -0.45, z, s1, 0.85 + ((i + (1 if side > 0 else 0)) % 3) * 0.08, False, False))
            if i % 2 == 1:
                x2 = side * (69.5 + (i % 4) * 2.8)
                trees.append((x2, -0.45, z + 3.2, s1 * 1.2, 0.78, False, False))

    # 3. South arrival park flanks
    for side in (-1, 1):
        for i in range(5):
            x = side * (25.5 + i * 7.2)
            z = 96.5 + (i % 2) * 5.5
            trees.append((x, -0.45, z, 1.25 + (i % 3) * 0.22, 0.90, False, False))

    # 4. Shady island flank trees
    island_coords = [
        (-20.5, -0.10, 52.8), (-26.0, -0.10, 47.5), (-31.8, -0.10, 41.8), (-37.2, -0.10, 36.5),
        ( 20.5, -0.10, 52.8), ( 26.0, -0.10, 47.5), ( 31.8, -0.10, 41.8), ( 37.2, -0.10, 36.5),
        (-21.5, -0.10, -3.5), ( 21.5, -0.10, -3.5),
    ]
    for i, (tx, ty, tz) in enumerate(island_coords):
        trees.append((tx, ty, tz, 1.05 + (i % 3) * 0.16, 0.92 + (i % 2) * 0.08, False, True))

    # 5. Tall front-corner palm trees
    trees.append(( 16.6, -0.05, 56.2, 1.15, 1.00, True, True))
    trees.append(( 18.4, -0.05, 54.6, 0.95, 0.95, True, True))
    trees.append((-16.8, -0.05, 55.8, 1.10, 1.00, True, True))

    _trees_cache = trees
    return _trees_cache


def _push_circle_out_of_segment(px, pz, radius, ax, az, bx, bz, half_thickness):
    abx, abz = bx - ax, bz - az
    ab_len_sq = abx * abx + abz * abz
    t = 0.0
    if ab_len_sq > 1e-6:
        t = max(0.0, min(1.0, ((px - ax) * abx + (pz - az) * abz) / ab_len_sq))
    cx, cz = ax + t * abx, az + t * abz
    dx, dz = px - cx, pz - cz
    min_dist = radius + half_thickness
    dist_sq = dx * dx + dz * dz
    if dist_sq >= min_dist * min_dist:
        return px, pz
    if dist_sq > 1e-6:
        dist = math.sqrt(dist_sq)
        push = min_dist - dist
        return px + (dx / dist) * push, pz + (dz / dist) * push
    length = math.sqrt(ab_len_sq)
    if length > 1e-6:
        return px + (-abz / length) * min_dist, pz + (abx / length) * min_dist
    return px, pz


def _push_circle_out_of_point(px, pz, cx, cz, min_dist):
    dx, dz = px - cx, pz - cz
    dist_sq = dx * dx + dz * dz
    if dist_sq >= min_dist * min_dist:
        return px, pz
    if dist_sq > 1e-6:
        dist = math.sqrt(dist_sq)
        push = min_dist - dist
        return px + (dx / dist) * push, pz + (dz / dist) * push
    return px + min_dist, pz


def _draw_sculpted_hedge_run(base_y, width, height, length):
    drawbox(0.0, base_y, 0.0, width, height, length, 0.09, 0.34, 0.10)
    drawbox(0.0, base_y + height, 0.0, width * 0.84, 0.08, length, 0.15, 0.46, 0.13)
    tufts = int(length / 1.35)
    for i in range(tufts):
        z_pos = -length * 0.5 + (i + 0.5) * (length / tufts)
        shade = 0.92 + (i % 3) * 0.06
        glPushMatrix()
        glColor3f(0.11 * shade, 0.40 * shade, 0.11 * shade)
        glTranslatef(0.0, base_y + height + 0.04, z_pos)
        glScalef(0.85, 0.65, 1.05)
        glutSolidSphere(width * 0.52, 6, 5)
        glPopMatrix()


def _draw_broadleaf_tree(tx, ty, tz, scale, shade):
    trunk_h = 1.45 * scale
    trunk_r = 0.18 * scale
    glPushMatrix()
    glTranslatef(tx, ty, tz)
    drawbox(0.0, 0.0, 0.0, trunk_r * 1.6, trunk_h, trunk_r * 1.6, 0.34, 0.22, 0.13)

    glColor3f(0.11 * shade, 0.38 * shade, 0.12 * shade)
    glPushMatrix()
    glTranslatef(0.0, trunk_h + 0.55 * scale, 0.0)
    glScalef(1.18, 0.85, 1.18)
    glutSolidSphere(1.05 * scale, 7, 6)
    glPopMatrix()

    glColor3f(0.15 * shade, 0.45 * shade, 0.14 * shade)
    glPushMatrix()
    glTranslatef(0.35 * scale, trunk_h + 0.82 * scale, 0.20 * scale)
    glutSolidSphere(0.75 * scale, 7, 6)
    glPopMatrix()

    glPushMatrix()
    glTranslatef(-0.35 * scale, trunk_h + 0.72 * scale, -0.22 * scale)
    glutSolidSphere(0.72 * scale, 7, 6)
    glPopMatrix()
    glPopMatrix()


def _draw_palm_tree(tx, ty, tz, scale, shade):
    seg_h = 0.65 * scale
    glPushMatrix()
    glTranslatef(tx, ty, tz)
    cur_x, cur_y = 0.0, 0.0
    for i in range(6):
        w = (0.17 - i * 0.015) * scale
        drawbox(cur_x, cur_y, 0.0, w, seg_h + 0.03, w, 0.42, 0.30, 0.20)
        cur_y += seg_h
        cur_x += 0.04 * scale

    glTranslatef(cur_x, cur_y, 0.0)
    glColor3f(0.16 * shade, 0.48 * shade, 0.14 * shade)
    for f in range(7):
        glPushMatrix()
        glRotatef(f * (360.0 / 7.0), 0.0, 1.0, 0.0)
        glRotatef(22.0, 0.0, 0.0, 1.0)
        glTranslatef(0.75 * scale, 0.0, 0.0)
        glScalef(1.55 * scale, 0.08 * scale, 0.26 * scale)
        glutSolidSphere(0.55, 6, 5)
        glPopMatrix()
    glPopMatrix()


def _draw_bollard_light(x, base_y, z, night_factor):
    drawbox(x, base_y, z, 0.14, 0.04, 0.14, 0.22, 0.20, 0.18)
    drawbox(x, base_y + 0.04, z, 0.09, 0.22, 0.09, 0.28, 0.24, 0.22)

    glPushAttrib(GL_LIGHTING_BIT)
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION,
                 [0.95 * night_factor, 0.68 * night_factor, 0.22 * night_factor, 1.0])
    drawbox(x, base_y + 0.26, z, 0.085, 0.075, 0.085,
            0.94, 0.86 - 0.12 * night_factor, 0.68 - 0.28 * night_factor)
    glPopAttrib()
    drawbox(x, base_y + 0.335, z, 0.125, 0.025, 0.125, 0.24, 0.21, 0.19)


def _draw_bengali_easel_wreath(x, base_y, z, yaw_deg, scale, style):
    glPushMatrix()
    glTranslatef(x, base_y, z)
    glRotatef(yaw_deg, 0.0, 1.0, 0.0)
    glScalef(scale, scale, scale)

    # Bamboo tripod easel stand
    glPushMatrix()
    glTranslatef(-0.15, 0.0, 0.03)
    glRotatef(-10.0, 0.0, 0.0, 1.0)
    drawbox(0.0, 0.0, 0.0, 0.026, 0.54, 0.026, 0.56, 0.44, 0.22)
    glPopMatrix()
    glPushMatrix()
    glTranslatef(0.15, 0.0, 0.03)
    glRotatef(10.0, 0.0, 0.0, 1.0)
    drawbox(0.0, 0.0, 0.0, 0.026, 0.54, 0.026, 0.56, 0.44, 0.22)
    glPopMatrix()
    glPushMatrix()
    glTranslatef(0.0, 0.0, -0.17)
    glRotatef(20.0, 1.0, 0.0, 0.0)
    drawbox(0.0, 0.0, 0.0, 0.026, 0.53, 0.026, 0.48, 0.37, 0.19)
    glPopMatrix()
    drawbox(0.0, 0.22, 0.03, 0.28, 0.022, 0.022, 0.52, 0.40, 0.20)

    # Tilted floral wreath disc
    glPushMatrix()
    glTranslatef(0.0, 0.39, 0.05)
    glRotatef(-12.0, 1.0, 0.0, 0.0)

    # Green foliage backing ring
    for i in range(18):
        a = i * (2.0 * _PI / 18.0)
        glColor3f(0.07, 0.34 + (i % 2) * 0.05, 0.12)
        glPushMatrix()
        glTranslatef(0.205 * math.cos(a), 0.205 * math.sin(a), -0.015)
        glScalef(1.15, 1.15, 0.55)
        glutSolidSphere(0.062, 6, 5)
        glPopMatrix()

    # Outer floral blooms
    for i in range(16):
        a = i * (2.0 * _PI / 16.0)
        if style == 0:
            glColor3f(1.00, 0.56, 0.05) if (i % 2 == 0) else glColor3f(1.00, 0.80, 0.10)
        elif style == 1:
            glColor3f(0.92, 0.14, 0.20) if (i % 3 == 0) else glColor3f(1.00, 0.62, 0.06)
        else:
            glColor3f(0.97, 0.96, 0.91) if (i % 2 == 0) else glColor3f(1.00, 0.76, 0.12)
        glPushMatrix()
        glTranslatef(0.185 * math.cos(a), 0.185 * math.sin(a), 0.015)
        glutSolidSphere(0.048, 6, 5)
        glPopMatrix()

    # Inner floral ring
    for i in range(12):
        a = (i + 0.5) * (2.0 * _PI / 12.0)
        if style == 0:
            glColor3f(0.94, 0.14, 0.22)
        elif style == 1:
            glColor3f(0.98, 0.95, 0.88)
        else:
            glColor3f(0.92, 0.15, 0.22)
        glPushMatrix()
        glTranslatef(0.115 * math.cos(a), 0.115 * math.sin(a), 0.025)
        glutSolidSphere(0.036, 5, 4)
        glPopMatrix()

    # Center medallion or ceremonial ribbon banner
    if style == 0:
        glColor3f(0.00, 0.42, 0.30)
        glPushMatrix()
        glScalef(1.0, 1.0, 0.35)
        glutSolidSphere(0.095, 8, 6)
        glPopMatrix()
        glColor3f(0.95, 0.16, 0.24)
        glPushMatrix()
        glTranslatef(0.0, 0.0, 0.028)
        glScalef(1.0, 1.0, 0.38)
        glutSolidSphere(0.052, 7, 5)
        glPopMatrix()
    else:
        drawbox(0.0, -0.025, 0.032, 0.28, 0.048, 0.012, 0.96, 0.94, 0.88)
        drawbox(0.0, -0.012, 0.040, 0.22, 0.020, 0.008, 0.88, 0.14, 0.20)

    # Draping crimson & gold ribbons
    glPushMatrix()
    glTranslatef(-0.045, -0.22, 0.018)
    glRotatef(-10.0, 0.0, 0.0, 1.0)
    drawbox(0.0, -0.14, 0.0, 0.038, 0.15, 0.008, 0.88, 0.14, 0.20)
    glPopMatrix()
    glPushMatrix()
    glTranslatef(0.045, -0.22, 0.018)
    glRotatef(10.0, 0.0, 0.0, 1.0)
    drawbox(0.0, -0.14, 0.0, 0.038, 0.15, 0.008, 0.96, 0.74, 0.14)
    glPopMatrix()

    glPopMatrix()
    glPopMatrix()


def _draw_laid_ground_wreath(x, base_y, z, scale, style):
    glPushMatrix()
    glTranslatef(x, base_y, z)
    glScalef(scale, scale, scale)

    for i in range(14):
        a = i * (2.0 * _PI / 14.0)
        glColor3f(0.08, 0.36, 0.12)
        glPushMatrix()
        glTranslatef(0.22 * math.cos(a), 0.025, 0.22 * math.sin(a))
        glScalef(1.15, 0.45, 1.15)
        glutSolidSphere(0.062, 5, 4)
        glPopMatrix()

    for i in range(14):
        a = (i + 0.5) * (2.0 * _PI / 14.0)
        m = (i + style) % 3
        if m == 0:
            glColor3f(1.00, 0.58, 0.05)
        elif m == 1:
            glColor3f(0.95, 0.15, 0.22)
        else:
            glColor3f(1.00, 0.82, 0.12)
        glPushMatrix()
        glTranslatef(0.20 * math.cos(a), 0.052, 0.20 * math.sin(a))
        glScalef(1.0, 0.65, 1.0)
        glutSolidSphere(0.046, 5, 4)
        glPopMatrix()

    for i in range(10):
        a = i * (2.0 * _PI / 10.0)
        glColor3f(0.97, 0.96, 0.91)
        glPushMatrix()
        glTranslatef(0.13 * math.cos(a), 0.048, 0.13 * math.sin(a))
        glScalef(1.0, 0.60, 1.0)
        glutSolidSphere(0.032, 5, 4)
        glPopMatrix()
    glPopMatrix()


def _draw_scattered_petals(base_y):
    glBegin(GL_QUADS)
    glNormal3f(0.0, 1.0, 0.0)
    for px, pz, s, c in _PETALS:
        if c == 0:
            glColor3f(0.92, 0.14, 0.22)
        elif c == 1:
            glColor3f(1.00, 0.56, 0.05)
        elif c == 2:
            glColor3f(1.00, 0.80, 0.12)
        else:
            glColor3f(0.96, 0.95, 0.90)
        glVertex3f(px - s, base_y, pz - s * 0.7)
        glVertex3f(px - s * 0.6, base_y, pz + s)
        glVertex3f(px + s, base_y, pz + s * 0.6)
        glVertex3f(px + s * 0.7, base_y, pz - s)
    glEnd()


def _draw_bench(x, base_y, z, yaw_deg):
    glPushMatrix()
    glTranslatef(x, base_y, z)
    glRotatef(yaw_deg, 0.0, 1.0, 0.0)
    drawbox(-0.46, 0.0, 0.0, 0.08, 0.16, 0.24, 0.78, 0.76, 0.72)
    drawbox( 0.46, 0.0, 0.0, 0.08, 0.16, 0.24, 0.78, 0.76, 0.72)
    drawbox(0.0, 0.16,  0.00, 1.18, 0.04, 0.28, 0.46, 0.28, 0.15)
    drawbox(0.0, 0.24, -0.12, 1.18, 0.14, 0.04, 0.42, 0.25, 0.14)
    glPopMatrix()


def _draw_entrance_pylon(x, base_y, z, night_factor):
    brick_tex = get_brick_texture()
    stone_tex = get_stone_texture()
    draw_textured_box(x, base_y,        z, 0.85, 0.18, 0.85, 0.90, 0.90, 0.88, stone_tex, 1.6)
    draw_textured_box(x, base_y + 0.18, z, 0.68, 1.25, 0.68, 0.82, 0.34, 0.25, brick_tex, 1.6)
    draw_textured_box(x, base_y + 1.43, z, 0.80, 0.12, 0.80, 0.92, 0.92, 0.89, stone_tex, 1.6)

    glPushAttrib(GL_LIGHTING_BIT)
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION,
                 [0.95 * night_factor, 0.70 * night_factor, 0.26 * night_factor, 1.0])
    drawbox(x, base_y + 1.55, z, 0.26, 0.22, 0.26, 0.96, 0.88, 0.68)
    glPopAttrib()
    drawbox(x, base_y + 1.77, z, 0.34, 0.05, 0.34, 0.26, 0.23, 0.21)


def _draw_floodlight_housing(x, base_y, z, night_factor):
    drawbox(x, base_y, z, 0.22, 0.08, 0.18, 0.20, 0.20, 0.22)
    glPushAttrib(GL_LIGHTING_BIT)
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION,
                 [1.0 * night_factor, 0.78 * night_factor, 0.36 * night_factor, 1.0])
    drawbox(x, base_y + 0.08, z - 0.02, 0.16, 0.06, 0.12, 0.95, 0.90, 0.74)
    glPopAttrib()


def toggle_details():
    global _details_enabled
    _details_enabled = not _details_enabled


def are_details_enabled():
    return _details_enabled


def set_details_enabled(enabled):
    global _details_enabled
    _details_enabled = bool(enabled)


def toggle_wreaths():
    global _wreaths_enabled
    _wreaths_enabled = not _wreaths_enabled


def are_wreaths_enabled():
    return _wreaths_enabled


def set_wreaths_enabled(enabled):
    global _wreaths_enabled
    _wreaths_enabled = bool(enabled)


def draw_hedges():
    hedge_h, hedge_w, base_y = 0.58, 0.72, 0.14
    diag_len = math.sqrt(28.4 * 28.4 + 28.4 * 28.4)
    for side in (-1, 1):
        s = float(side)
        glPushMatrix()
        glTranslatef(s * 18.70, 0.0, -3.2)
        _draw_sculpted_hedge_run(base_y, hedge_w, hedge_h, 8.8)
        glPopMatrix()

        glPushMatrix()
        glTranslatef(s * 32.90, 0.0, 15.30)
        glRotatef(s * 45.0, 0.0, 1.0, 0.0)
        _draw_sculpted_hedge_run(base_y, hedge_w, hedge_h, diag_len)
        glPopMatrix()


def draw_bengali_wreaths():
    if not _wreaths_enabled:
        return

    _draw_bengali_easel_wreath( 0.00, 1.20, 5.45,   0.0, 1.28, 0)
    _draw_bengali_easel_wreath(-1.35, 1.20, 5.72,  10.0, 1.08, 1)
    _draw_bengali_easel_wreath( 1.35, 1.20, 5.72, -10.0, 1.08, 1)
    _draw_bengali_easel_wreath(-2.75, 1.20, 6.18,  18.0, 1.04, 2)
    _draw_bengali_easel_wreath( 2.75, 1.20, 6.18, -18.0, 1.04, 2)
    _draw_bengali_easel_wreath(-4.15, 1.20, 6.45,  24.0, 1.00, 0)
    _draw_bengali_easel_wreath( 4.15, 1.20, 6.45, -24.0, 1.00, 0)
    _draw_bengali_easel_wreath(-5.55, 1.20, 6.65,  30.0, 0.96, 1)
    _draw_bengali_easel_wreath( 5.55, 1.20, 6.65, -30.0, 0.96, 1)

    _draw_laid_ground_wreath( 0.00, 1.204, 6.85, 1.15, 0)
    _draw_laid_ground_wreath(-0.95, 1.204, 6.55, 0.95, 1)
    _draw_laid_ground_wreath( 0.95, 1.204, 6.55, 0.95, 2)
    _draw_laid_ground_wreath(-2.15, 1.204, 6.88, 0.92, 2)
    _draw_laid_ground_wreath( 2.15, 1.204, 6.88, 0.92, 1)

    _draw_scattered_petals(1.208)

    _draw_bengali_easel_wreath(-5.6, 0.25, 11.2,  16.0, 1.08, 0)
    _draw_bengali_easel_wreath( 5.6, 0.25, 11.2, -16.0, 1.08, 0)


def draw_detail_trees_and_structures(night_factor):
    if not _details_enabled:
        return

    for tx, ty, tz, scale, shade, is_palm, _ in _get_trees():
        if is_palm:
            _draw_palm_tree(tx, ty, tz, scale, shade)
        else:
            _draw_broadleaf_tree(tx, ty, tz, scale, shade)

    for fx in (-6.2, -2.2, 2.2, 6.2):
        _draw_floodlight_housing(fx, 0.25, 11.1, night_factor)

    for side in (-1, 1):
        s = float(side)
        for i in range(6):
            _draw_bollard_light(s * 8.6, 0.25, 14.5 + i * 5.8, night_factor)
        for i in range(5):
            _draw_bollard_light(s * 6.2, -0.30, 65.0 + i * 6.0, night_factor)
        _draw_bench(s * 35.8, 0.254, 29.5, s * -90.0)
        _draw_bench(s * 14.0, -0.30, 94.5, 180.0)
        _draw_entrance_pylon(s * 7.1, -0.30, 91.2, night_factor)


def resolve_environment_collisions(x, z, player_radius):
    for side in (-1, 1):
        s = float(side)
        x, z = _push_circle_out_of_segment(x, z, player_radius, s * 18.7, -7.6, s * 18.7, 1.1, 0.40)
        x, z = _push_circle_out_of_segment(x, z, player_radius, s * 18.7,  1.1, s * 47.1, 29.5, 0.40)

    if _wreaths_enabled:
        wreath_pos = [
            (0.00, 5.45), (-1.35, 5.72), (1.35, 5.72), (-2.75, 6.18), (2.75, 6.18),
            (-4.15, 6.45), (4.15, 6.45), (-5.55, 6.65), (5.55, 6.65),
            (-5.60, 11.2), (5.60, 11.2),
        ]
        for wx, wz in wreath_pos:
            x, z = _push_circle_out_of_point(x, z, wx, wz, player_radius + 0.24)

    if not _details_enabled:
        return x, z

    for tx, _, tz, _, _, _, on_island in _get_trees():
        if on_island:
            x, z = _push_circle_out_of_point(x, z, tx, tz, player_radius + 0.25)

    x, z = _push_circle_out_of_point(x, z, -7.1, 91.2, player_radius + 0.46)
    x, z = _push_circle_out_of_point(x, z,  7.1, 91.2, player_radius + 0.46)
    return x, z
