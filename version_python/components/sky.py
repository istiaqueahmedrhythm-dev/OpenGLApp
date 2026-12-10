import math
from OpenGL.GL import (
    GL_AMBIENT,
    GL_BLEND,
    GL_COLOR_BUFFER_BIT,
    GL_CONSTANT_ATTENUATION,
    GL_DEPTH_BUFFER_BIT,
    GL_DEPTH_TEST,
    GL_DIFFUSE,
    GL_ENABLE_BIT,
    GL_EXP2,
    GL_FOG,
    GL_FOG_COLOR,
    GL_FOG_DENSITY,
    GL_FOG_HINT,
    GL_FOG_MODE,
    GL_LIGHT0,
    GL_LIGHT1,
    GL_LIGHT2,
    GL_LIGHTING,
    GL_LINEAR_ATTENUATION,
    GL_NICEST,
    GL_POINT_BIT,
    GL_POINTS,
    GL_POSITION,
    GL_QUADRATIC_ATTENUATION,
    GL_QUAD_STRIP,
    GL_SPECULAR,
    GL_TRIANGLE_FAN,
    glBegin,
    glClearColor,
    glColor3f,
    glColor4f,
    glDepthMask,
    glDisable,
    glEnable,
    glEnd,
    glFogf,
    glFogfv,
    glFogi,
    glHint,
    glLightf,
    glLightfv,
    glPointSize,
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

_PI = 3.14159265
_DEG_TO_RAD = _PI / 180.0

# (hour, zenithRGB, horizonRGB, lightRGB, ambientRGB, fogDensity)
_KEYFRAMES = [
    (0.00,  (0.02, 0.04, 0.10), (0.05, 0.08, 0.16), (0.22, 0.28, 0.45), (0.14, 0.17, 0.25), 0.0044),
    (5.00,  (0.05, 0.08, 0.20), (0.18, 0.20, 0.34), (0.32, 0.34, 0.50), (0.18, 0.20, 0.28), 0.0043),
    (6.25,  (0.26, 0.40, 0.68), (0.95, 0.56, 0.34), (0.96, 0.68, 0.46), (0.38, 0.30, 0.28), 0.0040),
    (8.50,  (0.28, 0.55, 0.88), (0.68, 0.82, 0.94), (0.96, 0.94, 0.88), (0.44, 0.45, 0.46), 0.0034),
    (12.50, (0.22, 0.52, 0.88), (0.66, 0.82, 0.94), (1.00, 0.98, 0.94), (0.48, 0.49, 0.50), 0.0032),
    (16.75, (0.26, 0.48, 0.82), (0.86, 0.72, 0.56), (0.98, 0.84, 0.66), (0.44, 0.40, 0.36), 0.0036),
    (18.25, (0.18, 0.26, 0.52), (0.94, 0.46, 0.28), (0.94, 0.54, 0.34), (0.36, 0.26, 0.26), 0.0042),
    (19.50, (0.06, 0.10, 0.24), (0.16, 0.20, 0.36), (0.28, 0.34, 0.52), (0.18, 0.20, 0.30), 0.0045),
    (24.00, (0.02, 0.04, 0.10), (0.05, 0.08, 0.16), (0.22, 0.28, 0.45), (0.14, 0.17, 0.25), 0.0044),
]

_CLOUDS = [
    (12.0,  22.0, 0.65, 1.15),
    (52.0,  31.0, 0.50, 1.35),
    (94.0,  19.0, 0.70, 1.05),
    (138.0, 38.0, 0.45, 1.40),
    (182.0, 25.0, 0.60, 1.20),
    (225.0, 34.0, 0.55, 1.28),
    (268.0, 21.0, 0.68, 1.10),
    (315.0, 42.0, 0.42, 1.30),
]

_time_of_day = 11.5
_elapsed_time = 0.0
_auto_cycle_time = False

_cur_zenith = [0.22, 0.52, 0.88]
_cur_horizon = [0.66, 0.82, 0.94]
_cur_light = [1.00, 0.98, 0.94]
_cur_ambient = [0.48, 0.49, 0.50]
_cur_fog_density = 0.0032

_sun_dir = [0.12, 0.94, 0.32]
_moon_dir = [-0.12, -0.94, -0.32]
_main_light_pos = [0.12, 0.94, 0.32, 0.0]
_night_factor = 0.0
_stars = []


def _lerp(a, b, t):
    return a + (b - a) * t


def _smoothstep01(edge0, edge1, x):
    t = max(0.0, min(1.0, (x - edge0) / (edge1 - edge0)))
    return t * t * (3.0 - 2.0 * t)


def _evaluate_sky_state():
    global _cur_fog_density, _night_factor

    idx = 0
    while idx + 1 < len(_KEYFRAMES) and _KEYFRAMES[idx + 1][0] < _time_of_day:
        idx += 1

    k0 = _KEYFRAMES[idx]
    k1 = _KEYFRAMES[min(idx + 1, len(_KEYFRAMES) - 1)]
    span = max(0.0001, k1[0] - k0[0])
    t = max(0.0, min(1.0, (_time_of_day - k0[0]) / span))
    t = t * t * (3.0 - 2.0 * t)

    for c in range(3):
        _cur_zenith[c] = _lerp(k0[1][c], k1[1][c], t)
        _cur_horizon[c] = _lerp(k0[2][c], k1[2][c], t)
        _cur_light[c] = _lerp(k0[3][c], k1[3][c], t)
        _cur_ambient[c] = _lerp(k0[4][c], k1[4][c], t)
    _cur_fog_density = _lerp(k0[5], k1[5], t)

    sun_angle = ((_time_of_day - 6.0) / 12.0) * _PI
    sx = math.cos(sun_angle)
    sy = math.sin(sun_angle) * 0.92
    sz = 0.35
    s_len = math.sqrt(sx * sx + sy * sy + sz * sz)
    _sun_dir[0], _sun_dir[1], _sun_dir[2] = sx / s_len, sy / s_len, sz / s_len
    _moon_dir[0], _moon_dir[1], _moon_dir[2] = -_sun_dir[0], -_sun_dir[1], -_sun_dir[2]

    _night_factor = 1.0 - _smoothstep01(-0.12, 0.16, _sun_dir[1])

    if _sun_dir[1] >= 0.02:
        _main_light_pos[0] = _sun_dir[0]
        _main_light_pos[1] = max(0.14, _sun_dir[1])
        _main_light_pos[2] = _sun_dir[2]
    else:
        _main_light_pos[0] = _moon_dir[0]
        _main_light_pos[1] = max(0.16, _moon_dir[1])
        _main_light_pos[2] = _moon_dir[2]
    _main_light_pos[3] = 0.0


def _build_orthonormal_basis(direction):
    ref = (0.0, 0.0, 1.0) if abs(direction[1]) > 0.92 else (0.0, 1.0, 0.0)
    rx = ref[1] * direction[2] - ref[2] * direction[1]
    ry = ref[2] * direction[0] - ref[0] * direction[2]
    rz = ref[0] * direction[1] - ref[1] * direction[0]
    r_len = math.sqrt(rx * rx + ry * ry + rz * rz)
    right = (rx / r_len, ry / r_len, rz / r_len)
    up = (
        direction[1] * right[2] - direction[2] * right[1],
        direction[2] * right[0] - direction[0] * right[2],
        direction[0] * right[1] - direction[1] * right[0],
    )
    return right, up


def _draw_celestial_disc(direction, dist, radius, r, g, b, center_alpha, edge_alpha):
    right, up = _build_orthonormal_basis(direction)
    cx, cy, cz = direction[0] * dist, direction[1] * dist, direction[2] * dist
    segs = 20

    glBegin(GL_TRIANGLE_FAN)
    glColor4f(r, g, b, center_alpha)
    glVertex3f(cx, cy, cz)
    glColor4f(r, g, b, edge_alpha)
    for i in range(segs + 1):
        a = i * 2.0 * _PI / segs
        ca = math.cos(a) * radius
        sa = math.sin(a) * radius
        glVertex3f(
            cx + right[0] * ca + up[0] * sa,
            cy + right[1] * ca + up[1] * sa,
            cz + right[2] * ca + up[2] * sa,
        )
    glEnd()


def _draw_stars(star_alpha):
    if star_alpha <= 0.02:
        return
    if not _stars:
        seed = 1337
        for _ in range(100):
            def nxt():
                nonlocal seed
                seed = (seed * 1664525 + 1013904223) & 0xFFFFFFFF
                return ((seed >> 8) & 0xFFFF) / 65535.0

            az = nxt() * 2.0 * _PI
            el = 0.10 + nxt() * (_PI * 0.48 - 0.10)
            ce = math.cos(el)
            _stars.append((ce * math.cos(az), math.sin(el), ce * math.sin(az),
                           nxt() * 2.0 * _PI, 1.6 + nxt() * 2.8, 0.60 + nxt() * 0.40))

    glPointSize(2.0)
    glBegin(GL_POINTS)
    for sx, sy, sz, phase, speed, bright in _stars:
        twinkle = 0.65 + 0.35 * math.sin(_elapsed_time * speed + phase)
        glColor4f(0.92, 0.95, 1.0, star_alpha * bright * twinkle)
        glVertex3f(sx * 134.0, sy * 134.0, sz * 134.0)
    glEnd()
    glPointSize(1.0)


def _draw_clouds():
    cr = min(1.0, _cur_light[0] * 0.72 + _cur_horizon[0] * 0.30)
    cg = min(1.0, _cur_light[1] * 0.72 + _cur_horizon[1] * 0.30)
    cb = min(1.0, _cur_light[2] * 0.72 + _cur_horizon[2] * 0.30)
    alpha = 0.78 - _night_factor * 0.45
    dist = 114.0

    for az_deg, el_deg, speed_deg, scale in _CLOUDS:
        cur_az = az_deg + _elapsed_time * speed_deg
        az = cur_az * _DEG_TO_RAD
        el = el_deg * _DEG_TO_RAD
        cx = dist * math.cos(el) * math.cos(az)
        cy = dist * math.sin(el)
        cz = dist * math.cos(el) * math.sin(az)

        glPushMatrix()
        glTranslatef(cx, cy, cz)
        glRotatef(-cur_az + 90.0, 0.0, 1.0, 0.0)
        glColor4f(cr, cg, cb, alpha)

        glPushMatrix()
        glScalef(6.2 * scale, 1.8 * scale, 2.5 * scale)
        glutSolidSphere(1.0, 7, 5)
        glPopMatrix()

        glPushMatrix()
        glTranslatef(-3.6 * scale, -0.3 * scale, 0.2 * scale)
        glScalef(3.8 * scale, 1.4 * scale, 2.0 * scale)
        glutSolidSphere(1.0, 7, 5)
        glPopMatrix()

        glPushMatrix()
        glTranslatef(3.8 * scale, -0.2 * scale, -0.2 * scale)
        glScalef(4.0 * scale, 1.5 * scale, 2.1 * scale)
        glutSolidSphere(1.0, 7, 5)
        glPopMatrix()
        glPopMatrix()


def reset_sky_time():
    global _time_of_day, _auto_cycle_time
    _time_of_day = 11.5
    _auto_cycle_time = False
    _evaluate_sky_state()


def update_sky(dt, rewind_held, forward_held):
    global _elapsed_time, _time_of_day
    _elapsed_time += dt

    time_delta = 0.0
    if rewind_held:
        time_delta -= 2.8 * dt
    if forward_held:
        time_delta += 2.8 * dt
    if _auto_cycle_time and not rewind_held and not forward_held:
        time_delta += 0.35 * dt

    if time_delta != 0.0:
        _time_of_day = (_time_of_day + time_delta) % 24.0

    _evaluate_sky_state()


def toggle_auto_sky_cycle():
    global _auto_cycle_time
    _auto_cycle_time = not _auto_cycle_time


def is_auto_sky_cycle_enabled():
    return _auto_cycle_time


def get_time_of_day():
    return _time_of_day


def get_elapsed_time():
    return _elapsed_time


def get_night_factor():
    return _night_factor


def format_time_of_day():
    total_minutes = int(round(_time_of_day * 60.0)) % (24 * 60)
    hour24 = total_minutes // 60
    minute = total_minutes % 60
    hour12 = hour24 % 12 or 12
    ampm = "AM" if hour24 < 12 else "PM"

    if 5.2 <= _time_of_day < 7.2:
        phase = "Sunrise"
    elif 7.2 <= _time_of_day < 11.0:
        phase = "Morning"
    elif 11.0 <= _time_of_day < 15.5:
        phase = "Midday"
    elif 15.5 <= _time_of_day < 17.5:
        phase = "Golden Hour"
    elif 17.5 <= _time_of_day < 19.2:
        phase = "Sunset"
    elif 19.2 <= _time_of_day < 20.5:
        phase = "Dusk"
    else:
        phase = "Night"

    auto_tag = " [AUTO]" if _auto_cycle_time else ""
    return f"{hour12:02d}:{minute:02d} {ampm} ({phase}){auto_tag}"


def apply_sky_light_positions():
    glLightfv(GL_LIGHT0, GL_POSITION, _main_light_pos)
    if _night_factor > 0.01:
        glLightfv(GL_LIGHT1, GL_POSITION, [0.0, 2.8, 9.5, 1.0])
        glLightfv(GL_LIGHT2, GL_POSITION, [0.0, 4.2, 34.0, 1.0])


def apply_sky_lighting_and_fog():
    _evaluate_sky_state()
    glClearColor(_cur_horizon[0], _cur_horizon[1], _cur_horizon[2], 1.0)

    diffuse = [_cur_light[0], _cur_light[1], _cur_light[2], 1.0]
    ambient = [_cur_ambient[0], _cur_ambient[1], _cur_ambient[2], 1.0]
    spec_scale = 0.85 * (1.0 - _night_factor * 0.55)
    specular = [_cur_light[0] * spec_scale, _cur_light[1] * spec_scale, _cur_light[2] * spec_scale, 1.0]

    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse)
    glLightfv(GL_LIGHT0, GL_AMBIENT, ambient)
    glLightfv(GL_LIGHT0, GL_SPECULAR, specular)

    if _night_factor > 0.01:
        glEnable(GL_LIGHT1)
        glEnable(GL_LIGHT2)

        nf = _night_factor
        warm_diff = [1.00 * nf, 0.72 * nf, 0.36 * nf, 1.0]
        warm_amb = [0.08 * nf, 0.05 * nf, 0.02 * nf, 1.0]
        warm_spec = [0.55 * nf, 0.42 * nf, 0.22 * nf, 1.0]

        glLightfv(GL_LIGHT1, GL_DIFFUSE, warm_diff)
        glLightfv(GL_LIGHT1, GL_AMBIENT, warm_amb)
        glLightfv(GL_LIGHT1, GL_SPECULAR, warm_spec)
        glLightf(GL_LIGHT1, GL_CONSTANT_ATTENUATION, 0.80)
        glLightf(GL_LIGHT1, GL_LINEAR_ATTENUATION, 0.024)
        glLightf(GL_LIGHT1, GL_QUADRATIC_ATTENUATION, 0.0009)

        pool_diff = [0.85 * nf, 0.65 * nf, 0.35 * nf, 1.0]
        glLightfv(GL_LIGHT2, GL_DIFFUSE, pool_diff)
        glLightfv(GL_LIGHT2, GL_AMBIENT, warm_amb)
        glLightfv(GL_LIGHT2, GL_SPECULAR, warm_spec)
        glLightf(GL_LIGHT2, GL_CONSTANT_ATTENUATION, 0.80)
        glLightf(GL_LIGHT2, GL_LINEAR_ATTENUATION, 0.030)
        glLightf(GL_LIGHT2, GL_QUADRATIC_ATTENUATION, 0.0012)
    else:
        glDisable(GL_LIGHT1)
        glDisable(GL_LIGHT2)

    apply_sky_light_positions()

    glEnable(GL_FOG)
    glFogi(GL_FOG_MODE, GL_EXP2)
    glFogfv(GL_FOG_COLOR, [_cur_horizon[0], _cur_horizon[1], _cur_horizon[2], 1.0])
    glFogf(GL_FOG_DENSITY, _cur_fog_density)
    glHint(GL_FOG_HINT, GL_NICEST)


def draw_sky_dome(center_x, center_y, center_z):
    glPushAttrib(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT | GL_POINT_BIT)
    glDisable(GL_LIGHTING)
    glDisable(GL_FOG)
    glDisable(GL_DEPTH_TEST)
    glDepthMask(False)
    glEnable(GL_BLEND)

    glPushMatrix()
    glTranslatef(center_x, center_y, center_z)

    dome_radius = 140.0
    stacks = 10
    slices = 24
    min_lat = -18.0 * _DEG_TO_RAD
    max_lat = 90.0 * _DEG_TO_RAD

    sun_glow = max(0.0, 1.0 - abs(_sun_dir[1]) * 3.2) * (1.0 - _night_factor * 0.6)

    for s in range(stacks):
        lat0 = _lerp(min_lat, max_lat, s / stacks)
        lat1 = _lerp(min_lat, max_lat, (s + 1) / stacks)
        b0 = pow(max(0.0, math.sin(lat0)), 0.65)
        b1 = pow(max(0.0, math.sin(lat1)), 0.65)
        clat0, slat0 = math.cos(lat0), math.sin(lat0)
        clat1, slat1 = math.cos(lat1), math.sin(lat1)

        glBegin(GL_QUAD_STRIP)
        for j in range(slices + 1):
            lon = (j / slices) * 2.0 * _PI
            cl, sl = math.cos(lon), math.sin(lon)

            for clat, slat, blend in ((clat0, slat0, b0), (clat1, slat1, b1)):
                nx, ny, nz = clat * cl, slat, clat * sl
                r = _lerp(_cur_horizon[0], _cur_zenith[0], blend)
                g = _lerp(_cur_horizon[1], _cur_zenith[1], blend)
                b = _lerp(_cur_horizon[2], _cur_zenith[2], blend)

                if sun_glow > 0.01:
                    dot_sun = max(0.0, nx * _sun_dir[0] + ny * _sun_dir[1] + nz * _sun_dir[2])
                    halo = pow(dot_sun, 5.0) * sun_glow
                    r = min(1.0, r + 0.42 * halo)
                    g = min(1.0, g + 0.22 * halo)
                    b = min(1.0, b + 0.05 * halo)

                glColor3f(r, g, b)
                glVertex3f(nx * dome_radius, ny * dome_radius, nz * dome_radius)
        glEnd()

    _draw_stars(_smoothstep01(0.15, 0.90, _night_factor))

    if _sun_dir[1] > -0.10:
        sv = _smoothstep01(-0.10, 0.06, _sun_dir[1])
        _draw_celestial_disc(_sun_dir, 132.0, 12.5,
                             _cur_light[0], _cur_light[1] * 0.85, _cur_light[2] * 0.65,
                             0.32 * sv, 0.0)
        _draw_celestial_disc(_sun_dir, 131.5, 4.2, 1.0, 0.96, 0.84, 0.95 * sv, 0.75 * sv)

    if _moon_dir[1] > -0.06:
        mv = _smoothstep01(-0.06, 0.08, _moon_dir[1])
        _draw_celestial_disc(_moon_dir, 132.0, 7.5, 0.70, 0.78, 0.96, 0.22 * mv, 0.0)
        _draw_celestial_disc(_moon_dir, 131.5, 3.1, 0.94, 0.96, 1.00, 0.92 * mv, 0.82 * mv)

    _draw_clouds()

    glPopMatrix()
    glPopAttrib()
