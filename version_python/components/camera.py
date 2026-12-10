import math
import sys
from OpenGL.GL import (
    GL_BLEND,
    GL_COLOR_BUFFER_BIT,
    GL_DEPTH_BUFFER_BIT,
    GL_DEPTH_TEST,
    GL_ENABLE_BIT,
    GL_FOG,
    GL_LIGHTING,
    GL_MODELVIEW,
    GL_PROJECTION,
    GL_QUADS,
    GL_STENCIL_TEST,
    glBegin,
    glColor3f,
    glColor4f,
    glDisable,
    glEnable,
    glEnd,
    glLoadIdentity,
    glMatrixMode,
    glPopAttrib,
    glPopMatrix,
    glPushAttrib,
    glPushMatrix,
    glRasterPos2f,
    glVertex2f,
    glViewport,
)
from OpenGL.GLU import gluLookAt, gluOrtho2D, gluPerspective
from OpenGL.GLUT import (
    GLUT_BITMAP_9_BY_15,
    GLUT_BITMAP_HELVETICA_18,
    GLUT_DOWN,
    GLUT_KEY_DOWN,
    GLUT_KEY_LEFT,
    GLUT_KEY_RIGHT,
    GLUT_KEY_UP,
    GLUT_LEFT_BUTTON,
    glutBitmapCharacter,
    glutSetWindowTitle,
)
from components.environment import are_details_enabled, are_wreaths_enabled, toggle_details, toggle_wreaths
from components.flag import next_secret_flag
from components.player import get_player_eye_y, get_player_x, get_player_z, reset_player, update_player
from components.sky import format_time_of_day, reset_sky_time, toggle_auto_sky_cycle, update_sky
from components.textures import are_textures_enabled, toggle_textures

# FreeGLUT Shift special key codes (defined safely across all PyOpenGL builds)
_GLUT_KEY_SHIFT_L = 0x0070
_GLUT_KEY_SHIFT_R = 0x0071

_PI = 3.14159265
_DEG_TO_RAD = _PI / 180.0
_RAD_TO_DEG = 180.0 / _PI

CAM_FIRST_PERSON = 0
CAM_FREE_FLY = 1

camera_mode = CAM_FIRST_PERSON
cam_x, cam_y, cam_z = 2.6, 0.81, 52.8
yaw, pitch = -93.0, 6.0
dir_x, dir_y, dir_z = -0.052, 0.105, -0.993
last_x, last_y = 400, 300

_win_w, _win_h = 800, 600
_key_state = set()
_arrow_up = False
_arrow_down = False
_arrow_left = False
_arrow_right = False
_shift_left = False
_shift_right = False
_is_left_dragging = False
_jump_queued = False
_show_hud = False
_show_help_hud = False

_is_panning = False
_orbit_angle = 0.0
_orbit_center = (0.0, 3.5, 18.0)
_orbit_radius = 54.0
_orbit_height = 13.0


def _update_direction_from_angles():
    global pitch, dir_x, dir_y, dir_z
    pitch = max(-85.0, min(85.0, pitch))
    yr = yaw * _DEG_TO_RAD
    pr = pitch * _DEG_TO_RAD
    dir_x = math.cos(yr) * math.cos(pr)
    dir_y = math.sin(pr)
    dir_z = math.sin(yr) * math.cos(pr)


def _sync_camera_from_player():
    global cam_x, cam_y, cam_z
    if camera_mode == CAM_FIRST_PERSON:
        cam_x = get_player_x()
        cam_y = get_player_eye_y()
        cam_z = get_player_z()


def _update_orbit_camera(dt):
    global _orbit_angle, cam_x, cam_y, cam_z, dir_x, dir_y, dir_z, yaw, pitch
    _orbit_angle = (_orbit_angle + 21.0 * dt) % 360.0
    rad = _orbit_angle * _DEG_TO_RAD
    cx, cy, cz = _orbit_center
    cam_x = cx - _orbit_radius * math.sin(rad)
    cam_y = _orbit_height
    cam_z = cz + _orbit_radius * math.cos(rad)

    tx, ty, tz = cx - cam_x, cy - cam_y, cz - cam_z
    length = math.sqrt(tx * tx + ty * ty + tz * tz)
    if length > 0.0001:
        dir_x, dir_y, dir_z = tx / length, ty / length, tz / length
    pitch = math.asin(max(-1.0, min(1.0, dir_y))) * _RAD_TO_DEG
    yaw = math.atan2(dir_z, dir_x) * _RAD_TO_DEG


def _set_camera_mode(next_mode):
    global camera_mode, _is_panning
    if camera_mode == next_mode:
        return
    camera_mode = next_mode
    if camera_mode != CAM_FREE_FLY:
        _is_panning = False
    _update_direction_from_angles()
    _sync_camera_from_player()
    update_window_title()


def _reset_camera_and_player():
    global _is_panning, _orbit_angle, cam_x, cam_y, cam_z, yaw, pitch
    reset_player()
    reset_sky_time()
    _is_panning = False
    _orbit_angle = 0.0
    if camera_mode == CAM_FREE_FLY:
        cam_x, cam_y, cam_z = 0.0, 10.0, 72.0
        yaw, pitch = -90.0, -9.0
        _update_direction_from_angles()
    else:
        yaw, pitch = -93.0, 6.0
        _update_direction_from_angles()
        _sync_camera_from_player()
    update_window_title()


def _draw_bitmap_text(x, y, font, text):
    glRasterPos2f(x, y)
    for ch in text:
        glutBitmapCharacter(font, ord(ch))


def update_window_title():
    mode_label = "1st-Person Walk"
    if camera_mode == CAM_FREE_FLY:
        mode_label = "Free-Fly (Orbit Pan)" if _is_panning else "Free-Fly"
    title = f"Jatiyo Sriti Shoudho - {mode_label} [I: HUD]"
    glutSetWindowTitle(title.encode("utf-8"))


def apply_camera():
    gluLookAt(cam_x, cam_y, cam_z, cam_x + dir_x, cam_y + dir_y, cam_z + dir_z, 0.0, 1.0, 0.0)


def update_camera_and_player(dt):
    global yaw, pitch, _is_panning, cam_x, cam_y, cam_z, _jump_queued

    update_sky(dt, "o" in _key_state, "p" in _key_state)
    sprinting = _shift_left or _shift_right

    any_arrow = _arrow_left or _arrow_right or _arrow_up or _arrow_down
    if any_arrow:
        _is_panning = False
        if _arrow_left:
            yaw -= 95.0 * dt
        if _arrow_right:
            yaw += 95.0 * dt
        if _arrow_up:
            pitch += 70.0 * dt
        if _arrow_down:
            pitch -= 70.0 * dt
        _update_direction_from_angles()

    move_forward = (1.0 if "w" in _key_state else 0.0) - (1.0 if "s" in _key_state else 0.0)
    move_right = (1.0 if "d" in _key_state else 0.0) - (1.0 if "a" in _key_state else 0.0)

    if camera_mode == CAM_FREE_FLY:
        any_free = (move_forward != 0.0) or (move_right != 0.0) or ("e" in _key_state) or ("q" in _key_state) or (" " in _key_state)
        if _is_panning and not any_free and not any_arrow:
            _update_orbit_camera(dt)
        else:
            if any_free and _is_panning:
                _is_panning = False
                update_window_title()

            yr = yaw * _DEG_TO_RAD
            right_x, right_z = -math.sin(yr), math.cos(yr)
            vx = dir_x * move_forward + right_x * move_right
            vy = dir_y * move_forward
            vz = dir_z * move_forward + right_z * move_right
            if "e" in _key_state or " " in _key_state:
                vy += 1.0
            if "q" in _key_state:
                vy -= 1.0
            v_len = math.sqrt(vx * vx + vy * vy + vz * vz)
            if v_len > 0.01:
                fly_speed = 26.0 if sprinting else 12.0
                cam_x += (vx / v_len) * fly_speed * dt
                cam_y += (vy / v_len) * fly_speed * dt
                cam_z += (vz / v_len) * fly_speed * dt
        _jump_queued = False
    else:
        do_jump = _jump_queued
        _jump_queued = False
        update_player(dt, move_forward, move_right, yaw, sprinting, do_jump)
        _sync_camera_from_player()


def keyboard_down(key, x, y):
    global _jump_queued, _is_panning, _orbit_angle, _show_hud, _show_help_hud
    ch = key.decode("latin-1") if isinstance(key, bytes) else key
    if ord(ch) == 27:
        sys.exit(0)

    k = ch.lower()
    _key_state.add(k)

    if k == " ":
        _jump_queued = True
    elif k == "v":
        _set_camera_mode(CAM_FREE_FLY if camera_mode == CAM_FIRST_PERSON else CAM_FIRST_PERSON)
    elif k == "1":
        _set_camera_mode(CAM_FIRST_PERSON)
    elif k == "2":
        _set_camera_mode(CAM_FREE_FLY)
    elif k == "f":
        if camera_mode != CAM_FREE_FLY:
            _set_camera_mode(CAM_FREE_FLY)
            _is_panning = True
            _orbit_angle = 0.0
            _update_orbit_camera(0.0)
        else:
            _is_panning = not _is_panning
            if _is_panning:
                _orbit_angle = 0.0
                _update_orbit_camera(0.0)
        update_window_title()
    elif k == "l":
        toggle_auto_sky_cycle()
        update_window_title()
    elif k in ("-", "_"):
        toggle_textures()
    elif k in ("=", "+"):
        toggle_details()
    elif k in ("0", ")"):
        toggle_wreaths()
    elif ch == "?":
        next_secret_flag()
    elif k == "r":
        _reset_camera_and_player()
    elif k == "i":
        _show_hud = not _show_hud
    elif k == "h":
        _show_help_hud = not _show_help_hud
        if _show_help_hud:
            _show_hud = True


def keyboard_up(key, x, y):
    ch = key.decode("latin-1") if isinstance(key, bytes) else key
    _key_state.discard(ch.lower())


def special_key_down(key, x, y):
    global _arrow_up, _arrow_down, _arrow_left, _arrow_right, _shift_left, _shift_right
    if key == GLUT_KEY_UP:
        _arrow_up = True
    elif key == GLUT_KEY_DOWN:
        _arrow_down = True
    elif key == GLUT_KEY_LEFT:
        _arrow_left = True
    elif key == GLUT_KEY_RIGHT:
        _arrow_right = True
    elif key == _GLUT_KEY_SHIFT_L:
        _shift_left = True
    elif key == _GLUT_KEY_SHIFT_R:
        _shift_right = True


def special_key_up(key, x, y):
    global _arrow_up, _arrow_down, _arrow_left, _arrow_right, _shift_left, _shift_right
    if key == GLUT_KEY_UP:
        _arrow_up = False
    elif key == GLUT_KEY_DOWN:
        _arrow_down = False
    elif key == GLUT_KEY_LEFT:
        _arrow_left = False
    elif key == GLUT_KEY_RIGHT:
        _arrow_right = False
    elif key == _GLUT_KEY_SHIFT_L:
        _shift_left = False
    elif key == _GLUT_KEY_SHIFT_R:
        _shift_right = False


def mouse_motion(x, y):
    global last_x, last_y, yaw, pitch, _is_panning
    if not _is_left_dragging:
        last_x, last_y = x, y
        return
    _is_panning = False
    yaw += (x - last_x) * 0.22
    pitch += (last_y - y) * 0.22
    last_x, last_y = x, y
    _update_direction_from_angles()
    _sync_camera_from_player()


def mouse_click(button, state, x, y):
    global last_x, last_y, _is_left_dragging
    last_x, last_y = x, y
    if button == GLUT_LEFT_BUTTON:
        _is_left_dragging = (state == GLUT_DOWN)


def reshape(w, h):
    global _win_w, _win_h
    if h == 0:
        h = 1
    _win_w, _win_h = w, h
    glViewport(0, 0, w, h)
    glMatrixMode(GL_PROJECTION)
    glLoadIdentity()
    gluPerspective(45.0, float(w) / float(h), 0.08, 260.0)
    glMatrixMode(GL_MODELVIEW)


def draw_hud():
    if not _show_hud:
        return

    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT)
    glDisable(GL_LIGHTING)
    glDisable(GL_FOG)
    glDisable(GL_DEPTH_TEST)
    glDisable(GL_STENCIL_TEST)
    glEnable(GL_BLEND)

    glMatrixMode(GL_PROJECTION)
    glPushMatrix()
    glLoadIdentity()
    gluOrtho2D(0.0, float(_win_w), 0.0, float(_win_h))

    glMatrixMode(GL_MODELVIEW)
    glPushMatrix()
    glLoadIdentity()

    mode_text = "MODE: 1st-Person Walk"
    if camera_mode == CAM_FREE_FLY:
        mode_text = "MODE: Free-Fly (Orbit Pan)" if _is_panning else "MODE: Free-Fly Drone"

    time_line = f"TIME: {format_time_of_day()}"
    toggle_line = (
        f"Tex [-]: {'ON' if are_textures_enabled() else 'OFF'} | "
        f"Details [=]: {'ON' if are_details_enabled() else 'OFF'} | "
        f"Wreaths [0]: {'ON' if are_wreaths_enabled() else 'OFF'}"
    )

    box_w = 545.0 if _show_help_hud else 520.0
    box_h = 276.0 if _show_help_hud else 88.0
    pad_x = 12.0
    top_y = float(_win_h) - 12.0

    glColor4f(0.06, 0.09, 0.12, 0.65)
    glBegin(GL_QUADS)
    glVertex2f(pad_x, top_y - box_h)
    glVertex2f(pad_x + box_w, top_y - box_h)
    glVertex2f(pad_x + box_w, top_y)
    glVertex2f(pad_x, top_y)
    glEnd()

    glColor3f(0.96, 0.84, 0.32)
    _draw_bitmap_text(pad_x + 10.0, top_y - 20.0, GLUT_BITMAP_HELVETICA_18, mode_text)

    glColor3f(0.68, 0.88, 1.00)
    _draw_bitmap_text(pad_x + 10.0, top_y - 38.0, GLUT_BITMAP_9_BY_15, time_line)

    glColor3f(0.76, 0.96, 0.78)
    _draw_bitmap_text(pad_x + 10.0, top_y - 56.0, GLUT_BITMAP_9_BY_15, toggle_line)

    glColor3f(0.92, 0.94, 0.96)
    if not _show_help_hud:
        _draw_bitmap_text(pad_x + 10.0, top_y - 74.0, GLUT_BITMAP_9_BY_15,
                          "[V] Mode | [O/P] Time | [-/=/0] Tex/Details/Wreaths | [H] Help")
    else:
        _draw_bitmap_text(pad_x + 10.0, top_y - 82.0,  GLUT_BITMAP_9_BY_15, "V / 1,2   : Toggle 1st-Person Walk / Free-Fly")
        _draw_bitmap_text(pad_x + 10.0, top_y - 102.0, GLUT_BITMAP_9_BY_15, "W A S D   : Walk (1st-Person) / Move (Free-Fly)")
        _draw_bitmap_text(pad_x + 10.0, top_y - 122.0, GLUT_BITMAP_9_BY_15, "Shift     : Sprint / Fast Fly")
        _draw_bitmap_text(pad_x + 10.0, top_y - 142.0, GLUT_BITMAP_9_BY_15, "Space     : Jump (Walk) / Fly Up (Free-Fly)")
        _draw_bitmap_text(pad_x + 10.0, top_y - 162.0, GLUT_BITMAP_9_BY_15, "Arrows / Left-Drag : Look Around")
        _draw_bitmap_text(pad_x + 10.0, top_y - 182.0, GLUT_BITMAP_9_BY_15, "E / Q     : Fly Up / Down (Free-Fly)")
        _draw_bitmap_text(pad_x + 10.0, top_y - 202.0, GLUT_BITMAP_9_BY_15, "O / P     : Move Time Backwards / Forwards   (L: Auto)")
        _draw_bitmap_text(pad_x + 10.0, top_y - 222.0, GLUT_BITMAP_9_BY_15, "- / = / 0 : Textures / Details / Bengali Flower Wreaths")
        _draw_bitmap_text(pad_x + 10.0, top_y - 242.0, GLUT_BITMAP_9_BY_15, "F: Orbit  R: Reset  I: Hide HUD  H: Hide Help  Esc: Quit")

    glPopMatrix()
    glMatrixMode(GL_PROJECTION)
    glPopMatrix()
    glMatrixMode(GL_MODELVIEW)
    glPopAttrib()
