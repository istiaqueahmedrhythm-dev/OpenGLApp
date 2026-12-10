import math
from components.environment import are_details_enabled, resolve_environment_collisions
from components.lawns import resolve_lawn_shrub_collisions

_PI = 3.14159265
_DEG_TO_RAD = _PI / 180.0

_PLAYER_SCALE = 0.34
_PLAYER_RADIUS = 0.16
_WALK_SPEED = 2.4
_SPRINT_SPEED = 5.2
_JUMP_VELOCITY = 3.6
_GRAVITY = -12.0

_player_x = 2.6
_player_y = 0.25
_player_z = 52.8
_player_vel_y = 0.0
_is_grounded = True

_walk_phase = 0.0
_move_blend = 0.0
_sprint_blend = 0.0
_head_bob_y = 0.0


def _push_circle_out_of_aabb(px, pz, radius, min_x, max_x, min_z, max_z):
    closest_x = max(min_x, min(px, max_x))
    closest_z = max(min_z, min(pz, max_z))
    dx, dz = px - closest_x, pz - closest_z
    dist_sq = dx * dx + dz * dz
    if dist_sq >= radius * radius:
        return px, pz
    if dist_sq > 1e-6:
        dist = math.sqrt(dist_sq)
        push = radius - dist
        return px + (dx / dist) * push, pz + (dz / dist) * push

    d_left = abs(px - min_x)
    d_right = abs(max_x - px)
    d_near = abs(pz - min_z)
    d_far = abs(max_z - pz)
    m = min(d_left, d_right, d_near, d_far)
    if m == d_left:
        return min_x - radius, pz
    if m == d_right:
        return max_x + radius, pz
    if m == d_near:
        return px, min_z - radius
    return px, max_z + radius


def _push_circle_out_of_segment(px, pz, radius, ax, az, bx, bz, half_thickness):
    abx, abz = bx - ax, bz - az
    ab_len_sq = abx * abx + abz * abz
    t = max(0.0, min(1.0, ((px - ax) * abx + (pz - az) * abz) / ab_len_sq)) if ab_len_sq > 1e-6 else 0.0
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


def _resolve_player_collisions(x, z):
    show_details = are_details_enabled()

    for _ in range(3):
        if show_details:
            if 62.5 < z < 92.0:
                if abs(x) <= 6.8:
                    x = max(-6.45, min(6.45, x))
                else:
                    z = 62.5 if z < 77.25 else 92.0
            elif z >= 92.0:
                x = max(-46.0, min(46.0, x))
                z = max(92.0, min(126.0, z))
                if abs(x) > 6.8 and z < 92.25:
                    z = 92.25
            else:
                z = max(-10.5, z)
                if z < 1.5:
                    x = max(-18.2, min(18.2, x))
                else:
                    ax = abs(x)
                    if ax - z > 16.9:
                        sign_x = 1.0 if x >= 0.0 else -1.0
                        excess = (ax - z - 16.9) * 0.5
                        x -= sign_x * excess
                        z += excess

                ax = abs(x)
                cdx, cdz = ax - 39.2, z - 29.5
                on_corner = (abs(cdx + cdz) * 0.70710678 <= 5.2) and (abs(cdx - cdz) * 0.70710678 <= 5.2)
                if not on_corner:
                    if z <= 55.5:
                        if ax + z > 68.2:
                            sign_x = 1.0 if x >= 0.0 else -1.0
                            excess = (ax + z - 68.2) * 0.5
                            x -= sign_x * excess
                            z -= excess
                    else:
                        t = (z - 55.5) / 7.0
                        max_half_w = 12.2 - t * 5.75
                        x = max(-max_half_w, min(max_half_w, x))

            x, z = _push_circle_out_of_aabb(x, z, _PLAYER_RADIUS, -4.2, 4.2, 71.0, 83.0)
        else:
            x = max(-115.0, min(115.0, x))
            z = max(-95.0, min(130.0, z))

        # Central reflecting pool
        x, z = _push_circle_out_of_aabb(x, z, _PLAYER_RADIUS, -5.0, 5.0, 13.0, 45.0)
        # Flagpole pedestal
        x, z = _push_circle_out_of_aabb(x, z, _PLAYER_RADIUS, -0.22, 0.22, 45.58, 46.02)

        # 7 monument wings
        for i in range(7):
            norm = i / 6.0
            halfspan = 2.5 + 12.0 * norm
            wingz = 6.0 - i * 0.15
            apexz = 3.8 - i * 1.65
            x, z = _push_circle_out_of_segment(x, z, _PLAYER_RADIUS, 0.0, apexz, -halfspan, wingz, 0.22)
            x, z = _push_circle_out_of_segment(x, z, _PLAYER_RADIUS, 0.0, apexz,  halfspan, wingz, 0.22)

        # Front brick triangle base on first wing
        x, z = _push_circle_out_of_segment(x, z, _PLAYER_RADIUS, -2.5, 4.61, 2.5, 4.61, 0.15)

        x, z = resolve_lawn_shrub_collisions(x, z, _PLAYER_RADIUS)
        x, z = resolve_environment_collisions(x, z, _PLAYER_RADIUS)

    return x, z


def _is_inside_beveled_podium(ax, z, t):
    half_w = 17.6 - t * 2.4
    back_z = -7.3 + t * 0.6
    side_front_z = 6.6 - t * 1.2
    front_half_w = 8.8 - t * 1.4
    front_z = 10.6 - t * 2.8

    if ax > half_w or z < back_z or z > front_z:
        return False
    if z <= side_front_z:
        return True
    frac = (z - side_front_z) / (front_z - side_front_z)
    max_x = half_w + (front_half_w - half_w) * frac
    return ax <= max_x


def get_ground_height(x, z):
    h = -0.45 if are_details_enabled() else -0.35
    ax = abs(x)

    if ((ax <= 7.0 and 62.5 <= z <= 92.0) or
        (ax <= 22.0 and 92.0 <= z <= 104.0) or
        (ax <= 6.0 and 104.0 <= z <= 131.0) or
        (22.0 <= ax <= 48.0 and 94.0 <= z <= 98.0)):
        h = max(h, -0.30)

    if 55.5 <= z <= 62.5 and ax <= 12.3:
        t = (z - 55.5) / 7.0
        h = max(h, 0.25 - 0.55 * t)

    if 1.1 <= z <= 29.5 and 8.8 <= (ax - z) <= 17.2:
        h = max(h, 0.14)

    on_main = (
        (-7.5 <= z <= 9.5 and ax <= 18.3) or
        (9.5 <= z <= 55.5 and (ax - z) <= 8.8 and (ax + z) <= 67.8)
    )
    cdx, cdz = ax - 39.2, z - 29.5
    on_corner = (abs(cdx + cdz) * 0.70710678 <= 5.3) and (abs(cdx - cdz) * 0.70710678 <= 5.3)
    if on_main or on_corner:
        h = max(h, 0.25)

    altar_dist = math.sqrt(x * x + (z - 50.0) * (z - 50.0))
    if altar_dist <= 2.30:
        h = max(h, 0.32)
    if altar_dist <= 1.75:
        h = max(h, 0.405)

    steps = 14
    step_h = (1.20 - 0.25) / steps
    for i in range(steps - 1, -1, -1):
        t = i / (steps - 1)
        if _is_inside_beveled_podium(ax, z, t):
            h = max(h, 0.25 + (i + 1) * step_h)
            break

    return h


def reset_player():
    global _player_x, _player_y, _player_z, _player_vel_y, _is_grounded
    global _walk_phase, _move_blend, _sprint_blend, _head_bob_y
    _player_x = 2.6
    _player_z = 52.8
    _player_y = get_ground_height(_player_x, _player_z)
    _player_vel_y = 0.0
    _is_grounded = True
    _walk_phase = 0.0
    _move_blend = 0.0
    _sprint_blend = 0.0
    _head_bob_y = 0.0


def update_player(dt, move_forward, move_right, camera_yaw_deg, sprinting, jump_pressed):
    global _player_x, _player_y, _player_z, _player_vel_y, _is_grounded
    global _walk_phase, _move_blend, _sprint_blend, _head_bob_y

    input_len = math.sqrt(move_forward * move_forward + move_right * move_right)
    is_moving = input_len > 0.01
    if input_len > 1.0:
        move_forward /= input_len
        move_right /= input_len

    yaw_rad = camera_yaw_deg * _DEG_TO_RAD
    fwd_x, fwd_z = math.cos(yaw_rad), math.sin(yaw_rad)
    right_x, right_z = -math.sin(yaw_rad), math.cos(yaw_rad)

    move_x = fwd_x * move_forward + right_x * move_right
    move_z = fwd_z * move_forward + right_z * move_right

    speed = _SPRINT_SPEED if sprinting else _WALK_SPEED
    if is_moving:
        _player_x += move_x * speed * dt
        _player_z += move_z * speed * dt

    _player_x, _player_z = _resolve_player_collisions(_player_x, _player_z)

    if jump_pressed and _is_grounded:
        _player_vel_y = _JUMP_VELOCITY
        _is_grounded = False

    ground_y = get_ground_height(_player_x, _player_z)
    if _is_grounded and (ground_y >= _player_y - 0.50) and (ground_y <= _player_y + 0.50):
        _player_y += (ground_y - _player_y) * min(1.0, dt * 18.0)
        _player_vel_y = 0.0
    else:
        _is_grounded = False
        _player_vel_y += _GRAVITY * dt
        _player_y += _player_vel_y * dt
        if _player_y <= ground_y:
            _player_y = ground_y
            _player_vel_y = 0.0
            _is_grounded = True

    target_move = 1.0 if (is_moving and _is_grounded) else 0.0
    target_sprint = 1.0 if (is_moving and sprinting and _is_grounded) else 0.0
    _move_blend += (target_move - _move_blend) * min(1.0, dt * 10.0)
    _sprint_blend += (target_sprint - _sprint_blend) * min(1.0, dt * 8.0)

    if is_moving and _is_grounded:
        cycle_speed = 9.0 + _sprint_blend * 4.5
        _walk_phase = (_walk_phase + dt * cycle_speed) % (2.0 * _PI)

    _head_bob_y = (
        math.sin(_walk_phase * 2.0) * (0.035 + _sprint_blend * 0.020) * _PLAYER_SCALE * _move_blend
        if _is_grounded else 0.0
    )


def get_player_x():
    return _player_x


def get_player_y():
    return _player_y


def get_player_z():
    return _player_z


def get_player_eye_y():
    return _player_y + 1.65 * _PLAYER_SCALE + _head_bob_y
