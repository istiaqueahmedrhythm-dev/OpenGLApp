from OpenGL.GL import (
    GL_ENABLE_BIT,
    GL_LINEAR,
    GL_LINEAR_MIPMAP_LINEAR,
    GL_MODULATE,
    GL_QUADS,
    GL_REPEAT,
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
    glColor3f,
    glEnable,
    glEnd,
    glGenTextures,
    glNormal3f,
    glPopAttrib,
    glPushAttrib,
    glTexCoord2f,
    glTexEnvi,
    glTexParameteri,
    glVertex3f,
)
from OpenGL.GLU import gluBuild2DMipmaps

_tex_brick = 0
_tex_grass = 0
_tex_stone = 0
_textures_ready = False
_textures_enabled = False  # Off by default; toggled with '-'


def _hash2i(x, y, seed):
    n = (x * 374761393 + y * 668265263 + seed * 1442695041) & 0xFFFFFFFF
    n = ((n ^ (n >> 13)) * 1274126177) & 0xFFFFFFFF
    n = n ^ (n >> 16)
    return (n & 0xFFFF) / 65535.0


def _to_byte(v):
    if v < 0.0:
        return 0
    if v > 1.0:
        return 255
    return int(v * 255.0)


def _upload_mipmapped_rgb(w, h, data):
    tex_id = glGenTextures(1)
    glBindTexture(GL_TEXTURE_2D, tex_id)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR)
    gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, w, h, GL_RGB, GL_UNSIGNED_BYTE, bytes(data))
    glBindTexture(GL_TEXTURE_2D, 0)
    return tex_id


def _build_brick_texture():
    global _tex_brick
    w, h = 64, 64
    img = bytearray(w * h * 3)
    brick_h = 8
    brick_w = 16

    for y in range(h):
        row = y // brick_h
        ly = y % brick_h
        offset_x = (row % 2) * (brick_w // 2)
        for x in range(w):
            sx = (x + offset_x) % w
            col = sx // brick_w
            lx = sx % brick_w

            is_mortar = (ly == 0 or lx == 0)
            is_joint = (y == 0 or x == 0)

            r_mod, g_mod, b_mod = 1.0, 1.0, 1.0
            if is_joint:
                base = 0.54
            elif is_mortar:
                base = 0.64
                r_mod, g_mod, b_mod = 0.96, 0.94, 0.92
            else:
                brick_var = (_hash2i(col, row, 11) - 0.5) * 0.16
                grain = (_hash2i(x, y, 29) - 0.5) * 0.08
                edge_dark = -0.05 if (ly == 1 or ly == brick_h - 1 or lx == 1 or lx == brick_w - 1) else 0.0
                base = 0.88 + brick_var + grain + edge_dark
                r_mod = 1.02
                g_mod = 0.96 + brick_var * 0.25
                b_mod = 0.92

            idx = (y * w + x) * 3
            img[idx] = _to_byte(base * r_mod)
            img[idx + 1] = _to_byte(base * g_mod)
            img[idx + 2] = _to_byte(base * b_mod)

    _tex_brick = _upload_mipmapped_rgb(w, h, img)


def _build_grass_texture():
    global _tex_grass
    w, h = 64, 64
    img = bytearray(w * h * 3)

    for y in range(h):
        stripe = 0.035 if ((y // 16) % 2 == 0) else -0.035
        for x in range(w):
            coarse = (_hash2i(x // 2, y // 2, 41) - 0.5) * 0.10
            fine = (_hash2i(x, y, 73) - 0.5) * 0.14
            v = 0.86 + stripe + coarse + fine

            idx = (y * w + x) * 3
            img[idx] = _to_byte(v * 0.90)
            img[idx + 1] = _to_byte(v * 1.04)
            img[idx + 2] = _to_byte(v * 0.86)

    _tex_grass = _upload_mipmapped_rgb(w, h, img)


def _build_stone_texture():
    global _tex_stone
    w, h = 64, 64
    img = bytearray(w * h * 3)

    for y in range(h):
        for x in range(w):
            grain = (_hash2i(x, y, 97) - 0.5) * 0.07
            seam = -0.10 if (x == 0 or y == 0) else 0.0
            v = 0.94 + grain + seam

            idx = (y * w + x) * 3
            img[idx] = _to_byte(v)
            img[idx + 1] = _to_byte(v * 0.99)
            img[idx + 2] = _to_byte(v * 0.97)

    _tex_stone = _upload_mipmapped_rgb(w, h, img)


def init_textures():
    global _textures_ready
    if _textures_ready:
        return
    _build_brick_texture()
    _build_grass_texture()
    _build_stone_texture()
    _textures_ready = True


def toggle_textures():
    global _textures_enabled
    _textures_enabled = not _textures_enabled


def are_textures_enabled():
    return _textures_enabled


def set_textures_enabled(enabled):
    global _textures_enabled
    _textures_enabled = bool(enabled)


def get_brick_texture():
    return _tex_brick if _textures_enabled else 0


def get_grass_texture():
    return _tex_grass if _textures_enabled else 0


def get_stone_texture():
    return _tex_stone if _textures_enabled else 0


def draw_textured_box(center_x, bottom_y, center_z, w, h, d, r, g, b, tex_id, tile_size=2.0):
    x0, x1 = center_x - w * 0.5, center_x + w * 0.5
    y0, y1 = bottom_y, bottom_y + h
    z0, z1 = center_z - d * 0.5, center_z + d * 0.5

    u_w = w / tile_size
    u_h = h / tile_size
    u_d = d / tile_size

    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT)
    if tex_id != 0:
        glEnable(GL_TEXTURE_2D)
        glBindTexture(GL_TEXTURE_2D, tex_id)
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE)

    glColor3f(r, g, b)
    glBegin(GL_QUADS)
    # Top (+Y)
    glNormal3f(0.0, 1.0, 0.0)
    glTexCoord2f(0.0, 0.0); glVertex3f(x0, y1, z0)
    glTexCoord2f(0.0, u_d); glVertex3f(x0, y1, z1)
    glTexCoord2f(u_w, u_d); glVertex3f(x1, y1, z1)
    glTexCoord2f(u_w, 0.0); glVertex3f(x1, y1, z0)
    # Bottom (-Y)
    glNormal3f(0.0, -1.0, 0.0)
    glTexCoord2f(0.0, 0.0); glVertex3f(x0, y0, z0)
    glTexCoord2f(u_w, 0.0); glVertex3f(x1, y0, z0)
    glTexCoord2f(u_w, u_d); glVertex3f(x1, y0, z1)
    glTexCoord2f(0.0, u_d); glVertex3f(x0, y0, z1)
    # Front (+Z)
    glNormal3f(0.0, 0.0, 1.0)
    glTexCoord2f(0.0, 0.0); glVertex3f(x0, y0, z1)
    glTexCoord2f(u_w, 0.0); glVertex3f(x1, y0, z1)
    glTexCoord2f(u_w, u_h); glVertex3f(x1, y1, z1)
    glTexCoord2f(0.0, u_h); glVertex3f(x0, y1, z1)
    # Back (-Z)
    glNormal3f(0.0, 0.0, -1.0)
    glTexCoord2f(0.0, 0.0); glVertex3f(x1, y0, z0)
    glTexCoord2f(u_w, 0.0); glVertex3f(x0, y0, z0)
    glTexCoord2f(u_w, u_h); glVertex3f(x0, y1, z0)
    glTexCoord2f(0.0, u_h); glVertex3f(x1, y1, z0)
    # Left (-X)
    glNormal3f(-1.0, 0.0, 0.0)
    glTexCoord2f(0.0, 0.0); glVertex3f(x0, y0, z0)
    glTexCoord2f(u_d, 0.0); glVertex3f(x0, y0, z1)
    glTexCoord2f(u_d, u_h); glVertex3f(x0, y1, z1)
    glTexCoord2f(0.0, u_h); glVertex3f(x0, y1, z0)
    # Right (+X)
    glNormal3f(1.0, 0.0, 0.0)
    glTexCoord2f(0.0, 0.0); glVertex3f(x1, y0, z1)
    glTexCoord2f(u_d, 0.0); glVertex3f(x1, y0, z0)
    glTexCoord2f(u_d, u_h); glVertex3f(x1, y1, z0)
    glTexCoord2f(0.0, u_h); glVertex3f(x1, y1, z1)
    glEnd()

    glPopAttrib()


def draw_textured_flat_quad(x0, z0, x1, z1, x2, z2, x3, z3,
                            y, r, g, b, tex_id, tile_size=2.4, rotate_uv45=False):
    inv_sqrt2 = 0.70710678

    def emit(x, z):
        if rotate_uv45:
            u = (x + z) * inv_sqrt2 / tile_size
            v = (x - z) * inv_sqrt2 / tile_size
        else:
            u = x / tile_size
            v = z / tile_size
        glTexCoord2f(u, v)
        glVertex3f(x, y, z)

    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT)
    if tex_id != 0:
        glEnable(GL_TEXTURE_2D)
        glBindTexture(GL_TEXTURE_2D, tex_id)
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE)

    glColor3f(r, g, b)
    glBegin(GL_QUADS)
    glNormal3f(0.0, 1.0, 0.0)
    emit(x0, z0)
    emit(x1, z1)
    emit(x2, z2)
    emit(x3, z3)
    glEnd()

    glPopAttrib()
