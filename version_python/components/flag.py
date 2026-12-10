import math
from OpenGL.GL import (
    GL_CLAMP,
    GL_COLOR_BUFFER_BIT,
    GL_ENABLE_BIT,
    GL_LINEAR,
    GL_LINEAR_MIPMAP_LINEAR,
    GL_MODULATE,
    GL_QUAD_STRIP,
    GL_RGB,
    GL_TEXTURE_2D,
    GL_TEXTURE_BIT,
    GL_TEXTURE_ENV,
    GL_TEXTURE_ENV_MODE,
    GL_TEXTURE_MAG_FILTER,
    GL_TEXTURE_MIN_FILTER,
    GL_TEXTURE_WRAP_S,
    GL_TEXTURE_WRAP_T,
    GL_UNSIGNED_BYTE,
    glBegin,
    glBindTexture,
    glColor4f,
    glEnable,
    glEnd,
    glGenTextures,
    glNormal3f,
    glPopAttrib,
    glPopMatrix,
    glPushAttrib,
    glPushMatrix,
    glRotatef,
    glTexCoord2f,
    glTexEnvi,
    glTexParameteri,
    glTranslatef,
    glVertex3f,
)
from OpenGL.GLU import gluBuild2DMipmaps, gluCylinder, gluDeleteQuadric, gluNewQuadric
from OpenGL.GLUT import glutSolidSphere
from components.geometry import drawbox

_PI = 3.14159265
_ASPECT = 5.0 / 3.0
_FLAG_COUNT = 17

# Lazy texture cache: each flag is generated the first time it is displayed (fast startup!)
_flag_textures = [0] * _FLAG_COUNT
_current_flag_index = 0

_MAPLE_POLY = [
    (0.00, -0.96), (0.038, -0.96), (0.048, -0.50),
    (0.48, -0.56), (0.44,  -0.38), (0.96,  -0.02),
    (0.80,  0.06), (0.88,   0.32), (0.58,   0.26),
    (0.52,  0.42), (0.34,   0.18), (0.44,   0.68),
    (0.22,  0.60), (0.00,   0.98),
]


def _to_byte(v):
    if v < 0.0:
        return 0
    if v > 1.0:
        return 255
    return int(v * 255.0)


def _in_star_n(px, py, cx, cy, outer_r, points, inner_ratio, rot_deg=0.0):
    dx, dy = px - cx, py - cy
    dist = math.sqrt(dx * dx + dy * dy)
    if dist > outer_r:
        return False
    if dist < 1e-6:
        return True

    sector = 2.0 * _PI / points
    half_sector = _PI / points
    inner_r = outer_r * inner_ratio
    rot_rad = rot_deg * (_PI / 180.0)
    ang = math.atan2(dy, dx) - (_PI * 0.5 + rot_rad)
    folded = (ang + 10.0 * _PI + half_sector) % sector
    a = abs(folded - half_sector)

    sin_half = math.sin(half_sector)
    edge_dist = (outer_r * inner_r * sin_half) / (
        inner_r * math.sin(half_sector - a) + outer_r * math.sin(a)
    )
    return dist <= edge_dist


def _in_star5(px, py, cx, cy, outer_r, rot_deg=0.0):
    return _in_star_n(px, py, cx, cy, outer_r, 5, 0.381966, rot_deg)


def _in_star7(px, py, cx, cy, outer_r, rot_deg=0.0):
    return _in_star_n(px, py, cx, cy, outer_r, 7, 0.44, rot_deg)


def _in_maple_leaf(px, py, cx, cy, scale):
    x = abs(px - cx) / scale
    y = (py - cy) / scale
    if x > 1.05 or y < -1.0 or y > 1.05:
        return False
    n = len(_MAPLE_POLY)
    inside = False
    j = n - 1
    for i in range(n):
        xi, yi = _MAPLE_POLY[i]
        xj, yj = _MAPLE_POLY[j]
        if ((yi > y) != (yj > y)) and (x < (xj - xi) * (y - yi) / (yj - yi + 1e-9) + xi):
            inside = not inside
        j = i
    return inside


def _in_segment(px, py, ax, ay, bx, by, half_w):
    abx, aby = bx - ax, by - ay
    len_sq = abx * abx + aby * aby
    t = max(0.0, min(1.0, ((px - ax) * abx + (py - ay) * aby) / len_sq)) if len_sq > 1e-8 else 0.0
    dx = px - (ax + t * abx)
    dy = py - (ay + t * aby)
    return (dx * dx + dy * dy) <= half_w * half_w


def _in_hammer_and_sickle(px, py, cx, cy, scale):
    lx = (px - cx) / scale
    ly = (py - cy) / scale
    if abs(lx) > 1.0 or abs(ly) > 1.0:
        return False

    if _in_segment(lx, ly, -0.34, 0.34, 0.56, -0.56, 0.072):
        return True

    hx, hy = lx + 0.34, ly - 0.34
    rx = (hx + hy) * 0.70710678
    ry = (-hx + hy) * 0.70710678
    max_hy = max(0.02, 0.125 * (1.0 - (rx - 0.08) / 0.28)) if rx > 0.08 else 0.125
    if -0.26 <= rx <= 0.32 and abs(ry) <= max_hy:
        return True

    if _in_segment(lx, ly, -0.30, -0.30, -0.64, -0.64, 0.088):
        return True
    if _in_segment(lx, ly, -0.16, -0.24, -0.34, -0.34, 0.058):
        return True

    odx, ody = lx - 0.02, ly - 0.08
    idx, idy = lx + 0.08, ly - 0.02
    if (odx * odx + ody * ody <= 0.62 * 0.62) and (idx * idx + idy * idy >= 0.49 * 0.49):
        ang = math.atan2(ody, odx) * (180.0 / _PI)
        if -108.0 <= ang <= 138.0:
            return True
    return False


def _sample_union_jack(u, v):
    px, py = u * _ASPECT, v
    dx, dy = px - 0.5 * _ASPECT, py - 0.5

    if abs(dx) < 0.10 or abs(dy) < 0.10:
        return (0.784, 0.063, 0.180)
    if abs(dx) < 0.165 or abs(dy) < 0.165:
        return (0.98, 0.98, 0.98)

    diag_len = math.sqrt(_ASPECT * _ASPECT + 1.0)
    d1 = (dy * _ASPECT - dx) / diag_len
    d2 = (dy * _ASPECT + dx) / diag_len

    if ((dx < 0.0 and dy > 0.0 and 0.0 < d2 < 0.044) or
        (dx > 0.0 and dy < 0.0 and -0.044 < d2 < 0.0) or
        (dx > 0.0 and dy > 0.0 and 0.0 < d1 < 0.044) or
        (dx < 0.0 and dy < 0.0 and -0.044 < d1 < 0.0)):
        return (0.784, 0.063, 0.180)

    if abs(d1) < 0.102 or abs(d2) < 0.102:
        return (0.98, 0.98, 0.98)
    return (0.004, 0.129, 0.412)


def _sample_flag_color(flag_idx, u, v):
    px, py = u * _ASPECT, v

    if flag_idx == 0:  # Bangladesh
        dx, dy = px - 0.45 * _ASPECT, py - 0.50
        r = 0.20 * _ASPECT
        return (0.96, 0.16, 0.25) if (dx * dx + dy * dy <= r * r) else (0.00, 0.42, 0.31)

    if flag_idx == 1:  # Pakistan
        if u < 0.25:
            return (0.98, 0.98, 0.98)
        cx, cy = 0.625 * _ASPECT, 0.50
        dx1, dy1 = px - cx, py - cy
        dx2, dy2 = px - (cx + 0.088), py - (cy + 0.068)
        in_crescent = (dx1 * dx1 + dy1 * dy1 <= 0.30 * 0.30) and (dx2 * dx2 + dy2 * dy2 >= 0.255 * 0.255)
        if in_crescent or _in_star5(px, py, cx + 0.165, cy + 0.130, 0.095, -20.0):
            return (0.98, 0.98, 0.98)
        return (0.004, 0.255, 0.110)

    if flag_idx == 2:  # India
        if v > 2.0 / 3.0:
            return (1.00, 0.60, 0.20)
        if v < 1.0 / 3.0:
            return (0.075, 0.533, 0.031)
        dx, dy = px - 0.5 * _ASPECT, py - 0.5
        r = math.sqrt(dx * dx + dy * dy)
        if r <= 0.145:
            if r >= 0.120 or r <= 0.024 or (r <= 0.125 and abs(math.sin(12.0 * math.atan2(dy, dx))) * r < 0.0062):
                return (0.00, 0.00, 0.50)
        return (0.98, 0.98, 0.98)

    if flag_idx == 3:  # China
        big_x, big_y = 0.167 * _ASPECT, 0.75
        if _in_star5(px, py, big_x, big_y, 0.145, 0.0):
            return (1.00, 0.87, 0.00)
        for sx, sy in ((0.333 * _ASPECT, 0.90), (0.400 * _ASPECT, 0.80),
                       (0.400 * _ASPECT, 0.65), (0.333 * _ASPECT, 0.55)):
            rot = (math.atan2(big_y - sy, big_x - sx) - _PI * 0.5) * (180.0 / _PI)
            if _in_star5(px, py, sx, sy, 0.052, rot):
                return (1.00, 0.87, 0.00)
        return (0.87, 0.16, 0.06)

    if flag_idx == 4:  # Russia
        if v > 2.0 / 3.0:
            return (0.97, 0.97, 0.98)
        if v < 1.0 / 3.0:
            return (0.835, 0.169, 0.118)
        return (0.00, 0.224, 0.651)

    if flag_idx == 5:  # European Union
        cx, cy = 0.5 * _ASPECT, 0.5
        for i in range(12):
            ang = i * (2.0 * _PI / 12.0)
            if _in_star5(px, py, cx + 0.333 * math.cos(ang), cy + 0.333 * math.sin(ang), 0.062, 0.0):
                return (1.00, 0.80, 0.00)
        return (0.00, 0.20, 0.60)

    if flag_idx == 6:  # Canada
        if u < 0.25 or u > 0.75:
            return (0.88, 0.05, 0.08)
        if _in_maple_leaf(px, py, 0.5 * _ASPECT, 0.49, 0.38):
            return (0.88, 0.05, 0.08)
        return (0.98, 0.98, 0.98)

    if flag_idx == 7:  # United Kingdom
        return _sample_union_jack(u, v)

    if flag_idx == 8:  # Ireland
        if u < 1.0 / 3.0:
            return (0.086, 0.608, 0.384)
        if u > 2.0 / 3.0:
            return (1.000, 0.533, 0.243)
        return (0.98, 0.98, 0.98)

    if flag_idx == 9:  # United States
        canton_w = 0.40
        canton_bot = 6.0 / 13.0
        if u <= canton_w and v >= canton_bot:
            cw_px = canton_w * _ASPECT
            ch_py = 1.0 - canton_bot
            for row in range(9):
                is_six = (row % 2 == 0)
                cols = 6 if is_six else 5
                sy = canton_bot + ch_py * ((row + 1.0) / 10.0)
                for col in range(cols):
                    u_frac = ((col * 2.0 + 1.0) / 12.0) if is_six else ((col * 2.0 + 2.0) / 12.0)
                    if _in_star5(px, py, cw_px * u_frac, sy, 0.024, 0.0):
                        return (0.98, 0.98, 0.98)
            return (0.15, 0.20, 0.42)
        stripe = min(12, max(0, int(v * 13.0)))
        return (0.70, 0.13, 0.20) if (stripe % 2 == 0) else (0.98, 0.98, 0.98)

    if flag_idx == 10:  # Soviet Union
        cx, cy = 0.18 * _ASPECT, 0.71
        if _in_hammer_and_sickle(px, py, cx, cy, 0.145):
            return (1.00, 0.84, 0.00)
        if _in_star5(px, py, cx, 0.895, 0.056, 0.0):
            return (0.80, 0.04, 0.04) if _in_star5(px, py, cx, 0.895, 0.036, 0.0) else (1.00, 0.84, 0.00)
        return (0.80, 0.04, 0.04)

    if flag_idx == 11:  # Bangladesh Awami League
        if u < 1.0 / 3.0:
            return (0.86, 0.10, 0.14)
        for su in (0.46, 0.60, 0.74, 0.88):
            if _in_star5(px, py, su * _ASPECT, 0.78, 0.068, 0.0):
                return (0.86, 0.10, 0.14)
        return (0.00, 0.42, 0.28)

    if flag_idx == 12:  # Bangladesh Nationalist Party (BNP)
        cx, cy = 0.50 * _ASPECT, 0.50
        dx, dy = px - cx, py - cy
        r = math.sqrt(dx * dx + dy * dy)
        if _in_star5(px, py, cx, 0.865, 0.064, 0.0):
            return (0.98, 0.98, 0.98)
        for s_idx, deg in enumerate((-26.0, -13.0, 0.0, 13.0, 26.0)):
            ang = (90.0 + deg) * (_PI / 180.0)
            length = 0.30 if s_idx == 2 else (0.27 if s_idx in (1, 3) else 0.23)
            bx = cx + math.cos(ang) * length
            by = (cy - 0.03) + math.sin(ang) * length
            if _in_segment(px, py, cx, cy - 0.03, bx, by, 0.011):
                return (0.98, 0.78, 0.12)
            for g in range(4):
                t = 0.45 + g * 0.17
                gx = cx + math.cos(ang) * (length * t)
                gy = (cy - 0.03) + math.sin(ang) * (length * t)
                if (px - gx) ** 2 + (py - gy) ** 2 <= 0.022 * 0.022:
                    return (0.98, 0.78, 0.12)
        ang = math.atan2(dy, dx)
        if (0.155 <= r <= 0.220) or (0.220 < r <= 0.262 and math.cos(12.0 * ang) > 0.20) or (r <= 0.048) or (r <= 0.165 and abs(math.sin(3.0 * ang)) * r < 0.014):
            return (0.06, 0.06, 0.07)
        return (0.86, 0.11, 0.16) if v >= 0.50 else (0.00, 0.44, 0.25)

    if flag_idx == 13:  # Bangladesh Jamaat-e-Islami
        cx, cy = 0.50 * _ASPECT, 0.48
        dx, dy = px - cx, py - cy
        in_scale = (
            _in_segment(px, py, cx, 0.27, cx, 0.66, 0.015) or
            _in_segment(px, py, cx - 0.12, 0.27, cx + 0.12, 0.27, 0.016) or
            _in_segment(px, py, cx - 0.27, 0.61, cx + 0.27, 0.61, 0.014)
        )
        if not in_scale:
            for side in (-1, 1):
                sx = cx + side * 0.25
                if (_in_segment(px, py, sx, 0.61, sx - 0.075, 0.42, 0.008) or
                    _in_segment(px, py, sx, 0.61, sx + 0.075, 0.42, 0.008)):
                    in_scale = True
                    break
                pdx, pdy = px - sx, py - 0.42
                if pdy <= 0.0 and (pdx * pdx + pdy * pdy <= 0.088 * 0.088):
                    if pdy >= -0.025 or (pdx * pdx + pdy * pdy >= 0.056 * 0.056):
                        in_scale = True
                        break
        if in_scale:
            return (0.98, 0.98, 0.96)
        in_arch = (
            (dy >= 0.0 and abs(math.sqrt(dx * dx + dy * dy) - 0.36) < 0.018) or
            (-0.26 <= dy < 0.0 and abs(abs(dx) - 0.36) < 0.018) or
            (abs(dy + 0.26) < 0.018 and abs(dx) <= 0.36)
        )
        if in_arch:
            return (0.94, 0.96, 0.94)
        if (dy >= 0.0 and dx * dx + dy * dy < 0.36 * 0.36) or (-0.26 < dy < 0.0 and abs(dx) < 0.36):
            return (0.04, 0.38, 0.19)
        return (0.12, 0.56, 0.28)

    if flag_idx == 14:  # Communist Party of Bangladesh (CPB)
        if _in_hammer_and_sickle(px, py, 0.50 * _ASPECT, 0.50, 0.29):
            return (0.98, 0.98, 0.98)
        return (0.84, 0.06, 0.08)

    if flag_idx == 15:  # Australia
        if u <= 0.50 and v >= 0.50:
            return _sample_union_jack(u * 2.0, (v - 0.50) * 2.0)
        if _in_star7(px, py, 0.25 * _ASPECT, 0.25, 0.145):
            return (0.98, 0.98, 0.98)
        for sx, sy in ((0.750 * _ASPECT, 0.17), (0.625 * _ASPECT, 0.56),
                       (0.750 * _ASPECT, 0.83), (0.860 * _ASPECT, 0.63)):
            if _in_star7(px, py, sx, sy, 0.070):
                return (0.98, 0.98, 0.98)
        if _in_star5(px, py, 0.800 * _ASPECT, 0.45, 0.042):
            return (0.98, 0.98, 0.98)
        return (0.004, 0.129, 0.412)

    if flag_idx == 16:  # New Zealand
        if u <= 0.50 and v >= 0.50:
            return _sample_union_jack(u * 2.0, (v - 0.50) * 2.0)
        for sx, sy, wr, rr in (
            (0.750 * _ASPECT, 0.18, 0.088, 0.060),
            (0.750 * _ASPECT, 0.80, 0.078, 0.052),
            (0.630 * _ASPECT, 0.56, 0.078, 0.052),
            (0.860 * _ASPECT, 0.62, 0.068, 0.045),
        ):
            if _in_star5(px, py, sx, sy, wr):
                return (0.80, 0.08, 0.17) if _in_star5(px, py, sx, sy, rr) else (0.98, 0.98, 0.98)
        return (0.004, 0.129, 0.412)

    return (0.00, 0.42, 0.31)


def _get_or_build_flag_texture(flag_idx):
    if _flag_textures[flag_idx] != 0:
        return _flag_textures[flag_idx]

    w, h = 160, 100
    img = bytearray(w * h * 3)
    for y in range(h):
        v = (y + 0.5) / h
        row_off = y * w * 3
        for x in range(w):
            u = (x + 0.5) / w
            r, g, b = _sample_flag_color(flag_idx, u, v)
            idx = row_off + x * 3
            img[idx] = _to_byte(r)
            img[idx + 1] = _to_byte(g)
            img[idx + 2] = _to_byte(b)

    tex_id = glGenTextures(1)
    glBindTexture(GL_TEXTURE_2D, tex_id)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR)
    gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, w, h, GL_RGB, GL_UNSIGNED_BYTE, bytes(img))
    glBindTexture(GL_TEXTURE_2D, 0)

    _flag_textures[flag_idx] = tex_id
    return tex_id


def init_flag_textures():
    # Pre-generate default Bangladesh flag at startup; others are built lazily on '?'
    _get_or_build_flag_texture(0)


def next_secret_flag():
    global _current_flag_index
    _current_flag_index = (_current_flag_index + 1) % _FLAG_COUNT


def _eval_flag_point(u, v, start_x, flag_bot_y, pole_z, flag_w, flag_h, anim_time):
    amp = 0.095 * (u ** 1.25) if u > 0.0 else 0.0
    wave_z = amp * (math.sin(u * 7.5 - anim_time * 4.8 + v * 1.1) +
                    0.28 * math.sin(u * 13.5 - anim_time * 7.6 - v * 2.2))
    out_x = start_x + u * flag_w * (1.0 - 0.025 * u)
    out_y = flag_bot_y + v * flag_h + 0.014 * u * math.cos(u * 5.0 - anim_time * 4.2)
    out_z = pole_z + wave_z
    return out_x, out_y, out_z


def _eval_flag_normal(u, v, start_x, flag_bot_y, pole_z, flag_w, flag_h, anim_time):
    du, dv = 0.01, 0.01
    x1, y1, z1 = _eval_flag_point(u - du, v, start_x, flag_bot_y, pole_z, flag_w, flag_h, anim_time)
    x2, y2, z2 = _eval_flag_point(u + du, v, start_x, flag_bot_y, pole_z, flag_w, flag_h, anim_time)
    tux, tuy, tuz = x2 - x1, y2 - y1, z2 - z1

    x1, y1, z1 = _eval_flag_point(u, v - dv, start_x, flag_bot_y, pole_z, flag_w, flag_h, anim_time)
    x2, y2, z2 = _eval_flag_point(u, v + dv, start_x, flag_bot_y, pole_z, flag_w, flag_h, anim_time)
    tvx, tvy, tvz = x2 - x1, y2 - y1, z2 - z1

    nx = tuy * tvz - tuz * tvy
    ny = tuz * tvx - tux * tvz
    nz = tux * tvy - tuy * tvx
    length = math.sqrt(nx * nx + ny * ny + nz * nz)
    if length > 1e-6:
        return nx / length, ny / length, nz / length
    return 0.0, 0.0, 1.0


def drawflag(pole_x, base_y, pole_z, alpha=1.0, anim_time=0.0):
    tex_id = _get_or_build_flag_texture(_current_flag_index)

    pedestal_h = 0.08
    pole_height = 3.80

    # Stone pedestal
    drawbox(pole_x, base_y, pole_z, 0.36, pedestal_h, 0.36, 0.86, 0.86, 0.84)

    # Tapered metallic flagpole
    glPushMatrix()
    glColor4f(0.88, 0.89, 0.92, alpha)
    glTranslatef(pole_x, base_y + pedestal_h, pole_z)
    glRotatef(-90.0, 1.0, 0.0, 0.0)
    quad = gluNewQuadric()
    gluCylinder(quad, 0.032, 0.018, pole_height, 12, 1)
    gluDeleteQuadric(quad)
    glPopMatrix()

    # Golden finial ball
    glPushMatrix()
    glColor4f(0.92, 0.80, 0.15, alpha)
    glTranslatef(pole_x, base_y + pedestal_h + pole_height + 0.045, pole_z)
    glutSolidSphere(0.055, 10, 10)
    glPopMatrix()

    # Waving flag cloth mesh
    flag_w, flag_h = 1.00, 0.60
    flag_top_y = base_y + pedestal_h + pole_height - 0.06
    flag_bot_y = flag_top_y - flag_h
    start_x = pole_x + 0.022
    cols, rows = 16, 8

    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT | GL_COLOR_BUFFER_BIT)
    glEnable(GL_TEXTURE_2D)
    glBindTexture(GL_TEXTURE_2D, tex_id)
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE)
    glColor4f(1.0, 1.0, 1.0, alpha)

    for r in range(rows):
        v0 = r / rows
        v1 = (r + 1) / rows
        glBegin(GL_QUAD_STRIP)
        for c in range(cols + 1):
            u = c / cols
            x, y, z = _eval_flag_point(u, v0, start_x, flag_bot_y, pole_z, flag_w, flag_h, anim_time)
            nx, ny, nz = _eval_flag_normal(u, v0, start_x, flag_bot_y, pole_z, flag_w, flag_h, anim_time)
            glNormal3f(nx, ny, nz)
            glTexCoord2f(u, v0)
            glVertex3f(x, y, z)

            x, y, z = _eval_flag_point(u, v1, start_x, flag_bot_y, pole_z, flag_w, flag_h, anim_time)
            nx, ny, nz = _eval_flag_normal(u, v1, start_x, flag_bot_y, pole_z, flag_w, flag_h, anim_time)
            glNormal3f(nx, ny, nz)
            glTexCoord2f(u, v1)
            glVertex3f(x, y, z)
        glEnd()

    glPopAttrib()
