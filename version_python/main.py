import os
import sys

# Ensure imports work whether launched from repo root or version_python/
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from OpenGL.GL import (
    GL_AMBIENT_AND_DIFFUSE,
    GL_ALWAYS,
    GL_BLEND,
    GL_CLIP_PLANE0,
    GL_COLOR_BUFFER_BIT,
    GL_COLOR_MATERIAL,
    GL_DEPTH_BUFFER_BIT,
    GL_DEPTH_TEST,
    GL_EQUAL,
    GL_FRONT_AND_BACK,
    GL_KEEP,
    GL_LIGHT0,
    GL_LIGHTING,
    GL_MODELVIEW,
    GL_NORMALIZE,
    GL_ONE_MINUS_SRC_ALPHA,
    GL_REPLACE,
    GL_SRC_ALPHA,
    GL_STENCIL_BUFFER_BIT,
    GL_STENCIL_TEST,
    glBlendFunc,
    glClear,
    glClipPlane,
    glColorMask,
    glColorMaterial,
    glDepthMask,
    glDisable,
    glEnable,
    glLoadIdentity,
    glMatrixMode,
    glPopMatrix,
    glPushMatrix,
    glScalef,
    glStencilFunc,
    glStencilOp,
    glTranslatef,
)
from OpenGL.GLUT import (
    GLUT_DEPTH,
    GLUT_DOUBLE,
    GLUT_ELAPSED_TIME,
    GLUT_MULTISAMPLE,
    GLUT_RGBA,
    GLUT_STENCIL,
    glutCreateWindow,
    glutDisplayFunc,
    glutGet,
    glutIgnoreKeyRepeat,
    glutInit,
    glutInitDisplayMode,
    glutInitWindowSize,
    glutKeyboardFunc,
    glutKeyboardUpFunc,
    glutMainLoop,
    glutMotionFunc,
    glutMouseFunc,
    glutPostRedisplay,
    glutReshapeFunc,
    glutSpecialFunc,
    glutSpecialUpFunc,
    glutSwapBuffers,
    glutTimerFunc,
)

from components import camera
from components.environment import draw_bengali_wreaths, draw_detail_trees_and_structures, draw_hedges
from components.flag import drawflag, init_flag_textures
from components.ground import draw_detail_water, drawground
from components.lawns import drawlawns
from components.monument import drawallwings
from components.player import reset_player
from components.pool import drawpool, drawwater, drawwater_mask, water_y
from components.sky import (
    apply_sky_light_positions,
    apply_sky_lighting_and_fog,
    draw_sky_dome,
    get_elapsed_time,
    get_night_factor,
    reset_sky_time,
)
from components.textures import init_textures

_last_frame_ms = 0


def timer_update(value):
    global _last_frame_ms
    now_ms = glutGet(GLUT_ELAPSED_TIME)
    dt = (now_ms - _last_frame_ms) * 0.001
    _last_frame_ms = now_ms

    if dt <= 0.0:
        dt = 0.016
    dt = min(dt, 0.05)

    camera.update_camera_and_player(dt)
    glutPostRedisplay()
    glutTimerFunc(16, timer_update, 0)


def display():
    apply_sky_lighting_and_fog()
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT)
    glMatrixMode(GL_MODELVIEW)
    glLoadIdentity()
    camera.apply_camera()
    apply_sky_light_positions()

    anim_time = get_elapsed_time()
    night_factor = get_night_factor()

    # 1. Sky dome + normal opaque scene
    draw_sky_dome(camera.cam_x, camera.cam_y, camera.cam_z)
    drawallwings()
    drawflag(0.0, 0.25, 45.8, 1.0, anim_time)
    drawpool()
    drawground()
    drawlawns()
    draw_hedges()
    draw_bengali_wreaths()
    draw_detail_trees_and_structures(night_factor)

    # Extra lake & second bridge pool water rendered BEFORE central pool stencil pass
    draw_detail_water(anim_time)

    if camera.cam_y > water_y:
        # 2. Stamp visible central pool water pixels into the stencil buffer
        glEnable(GL_STENCIL_TEST)
        glColorMask(False, False, False, False)
        glDepthMask(False)
        glStencilFunc(GL_ALWAYS, 1, 0xFF)
        glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE)
        drawwater_mask()

        # 3. Reset depth buffer and restrict drawing to stencil == 1
        glColorMask(True, True, True, True)
        glDepthMask(True)
        glClear(GL_DEPTH_BUFFER_BIT)
        glStencilFunc(GL_EQUAL, 1, 0xFF)
        glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP)

        # 4. Draw mirrored sky & scene across Y = water_y
        glPushMatrix()
        glTranslatef(0.0, 2.0 * water_y, 0.0)
        glScalef(1.0, -1.0, 1.0)
        apply_sky_light_positions()

        draw_sky_dome(camera.cam_x, camera.cam_y, camera.cam_z)

        glClipPlane(GL_CLIP_PLANE0, [0.0, 1.0, 0.0, -water_y])
        glEnable(GL_CLIP_PLANE0)

        drawallwings()
        drawflag(0.0, 0.25, 45.8, 1.0, anim_time)
        drawpool()
        drawlawns()
        draw_hedges()
        draw_bengali_wreaths()
        draw_detail_trees_and_structures(night_factor)

        glDisable(GL_CLIP_PLANE0)
        glPopMatrix()
        apply_sky_light_positions()

        # 5. Blend shimmering central reflecting pool water over the reflection
        glEnable(GL_BLEND)
        glDisable(GL_DEPTH_TEST)
        drawwater(anim_time)
        glEnable(GL_DEPTH_TEST)
        glDisable(GL_BLEND)
        glDisable(GL_STENCIL_TEST)
    else:
        glEnable(GL_BLEND)
        glDepthMask(False)
        drawwater(anim_time)
        glDepthMask(True)
        glDisable(GL_BLEND)

    camera.draw_hud()
    glutSwapBuffers()


def main():
    global _last_frame_ms
    glutInit(sys.argv)
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH | GLUT_STENCIL | GLUT_MULTISAMPLE)
    glutInitWindowSize(800, 600)
    glutCreateWindow(b"Jatiyo Sriti Shoudho")

    glEnable(GL_DEPTH_TEST)
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA)

    glEnable(GL_LIGHTING)
    glEnable(GL_LIGHT0)
    glEnable(GL_COLOR_MATERIAL)
    glEnable(GL_NORMALIZE)
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE)

    init_textures()
    init_flag_textures()
    reset_player()
    reset_sky_time()
    camera.update_window_title()
    glutIgnoreKeyRepeat(1)
    _last_frame_ms = glutGet(GLUT_ELAPSED_TIME)

    glutDisplayFunc(display)
    glutReshapeFunc(camera.reshape)
    glutKeyboardFunc(camera.keyboard_down)
    glutKeyboardUpFunc(camera.keyboard_up)
    glutSpecialFunc(camera.special_key_down)
    glutSpecialUpFunc(camera.special_key_up)
    glutMouseFunc(camera.mouse_click)
    glutMotionFunc(camera.mouse_motion)
    glutTimerFunc(16, timer_update, 0)

    glutMainLoop()


if __name__ == "__main__":
    main()
