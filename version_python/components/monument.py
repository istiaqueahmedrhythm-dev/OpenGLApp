from OpenGL.GL import (
    GL_QUADS,
    GL_TRIANGLES,
    glBegin,
    glColor3f,
    glEnd,
    glNormal3f,
    glVertex3f,
)
from components.geometry import drawbox, set_triangle_normal
from components.platform import drawplatform


def drawwing(basey, height, halfspan, apexz, wingz, colorbw, is_first_wing=False):
    thickness = 0.35
    innerheight = height * 0.2

    for side in (-1, 1):
        s = float(side)

        # Front face of the wing
        glColor3f(colorbw * 0.85, colorbw * 0.85, colorbw * 0.85)
        glBegin(GL_TRIANGLES)
        glNormal3f(-s * 0.25, 0.15, 0.95)
        glVertex3f(0.0, basey, apexz + thickness * 0.5)
        glVertex3f(0.0, height + basey, apexz + thickness * 0.5)
        glVertex3f(s * halfspan, basey, wingz + thickness * 0.5)
        glEnd()

        # Back face of the wing
        glColor3f(colorbw, colorbw, colorbw)
        glBegin(GL_TRIANGLES)
        glNormal3f(s * 0.25, -0.15, -0.95)
        glVertex3f(s * halfspan, basey, wingz - thickness * 0.5)
        glVertex3f(0.0, height + basey, apexz - thickness * 0.5)
        glVertex3f(0.0, basey, apexz - thickness * 0.5)
        glEnd()

        # Top rim
        glColor3f(colorbw * 1.15, colorbw * 1.15, colorbw * 1.15)
        glBegin(GL_QUADS)
        glNormal3f(s * 0.7, 0.7, 0.0)
        glVertex3f(0.0, basey + height, apexz + thickness * 0.5)
        glVertex3f(0.0, basey + height, apexz - thickness * 0.5)
        glVertex3f(s * halfspan, basey, wingz - thickness * 0.5)
        glVertex3f(s * halfspan, basey, wingz + thickness * 0.5)
        glEnd()

        # Sloped front brick triangle & horizontal bar on the first wing (i == 0)
        if is_first_wing:
            tri_top_y = basey + innerheight * 1.15
            tri_top_z = apexz + thickness * 0.55
            tri_base_y = basey
            tri_base_z = wingz + thickness * 0.55
            tri_span_x = halfspan

            glColor3f(0.76, 0.28, 0.22)
            glBegin(GL_TRIANGLES)
            set_triangle_normal(
                0.0, tri_top_y, tri_top_z,
                -tri_span_x, tri_base_y, tri_base_z,
                tri_span_x, tri_base_y, tri_base_z,
            )
            glVertex3f(0.0, tri_top_y, tri_top_z)
            glVertex3f(-tri_span_x, tri_base_y, tri_base_z)
            glVertex3f(tri_span_x, tri_base_y, tri_base_z)
            glEnd()

            bar_ratio = 0.33
            bar_y = basey + height * bar_ratio
            span_at_bar = halfspan * (1.0 - bar_ratio)
            z_at_bar = apexz + (wingz - apexz) * (1.0 - bar_ratio)
            drawbox(0.0, bar_y - 0.12, z_at_bar, span_at_bar * 2.0, 0.24, thickness * 1.1,
                    colorbw * 0.75, colorbw * 0.75, colorbw * 0.75)


def drawallwings():
    drawplatform()
    platform_height = 1.20
    for i in range(7):
        norm = i / 6.0
        height = 15.0 + (3.5 - 15.0) * (norm ** 0.82)
        half_outside_span = 2.5 + (14.5 - 2.5) * norm
        wingz = 6.0 - i * 0.15
        apexz = 3.8 - i * 1.65
        color = 0.75 - i * 0.03
        drawwing(platform_height, height, half_outside_span, apexz, wingz, color, i == 0)
