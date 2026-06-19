#include "projection.h"
#include <cmath>

Projection::Projection() {
    reso_x = 640.0;
    reso_y = 480.0;
    eyep = vec3(0, 0, 0);
    forward = vec3(0, 0, 1);
    right = vec3(1, 0, 0);
    up = vec3(0, 1, 0);
    f = 1.0;
}

void Projection::set_resolution(double width, double height) {
    reso_x = width;
    reso_y = height;
}

void Projection::set_camera(const vec3& eye_pos, const vec3& view_dir, const vec3& up_vec, double fov_radians) {
    eyep = eye_pos;

    vec3 vdir = view_dir;
    forward = const_cast<vec3&>(vdir).normalize();

    vec3 worldUp = up_vec;
    float dot_check = std::abs(forward[1]);
    if (dot_check > 0.99f) {
        worldUp = vec3(1.0, 0.0, 0.0);
    }

    vec3 r = forward.cross(worldUp);
    right = const_cast<vec3&>(r).normalize();
    vec3 u = right.cross(forward);
    up = const_cast<vec3&>(u).normalize();

    f = reso_y / (2.0 * std::tan(fov_radians / 2.0));
}

vec2 Projection::world_to_screen(const vec3& world_pos) const {
    vec3 rel = world_pos - eyep;

    double x = rel * right;
    double y = rel * up;
    double z = rel * forward;

    if (z < 0.1) return vec2(-1.0, -1.0);

    double screen_x = reso_x / 2.0 + (x * f) / z;
    double screen_y = reso_y / 2.0 - (y * f) / z;

    return vec2(screen_x, screen_y);
}

bool Projection::is_in_front(const vec3& world_pos) const {
    vec3 rel = world_pos - eyep;
    return (rel * forward) >= 0.1;
}
