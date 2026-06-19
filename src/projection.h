#pragma once

#include "math3d.h"

class Projection {
private:
    double reso_x;
    double reso_y;
    vec3 eyep;
    vec3 forward;
    vec3 right;
    vec3 up;
    double f;
public:
    Projection();
    void set_resolution(double width, double height);
    void set_camera(const vec3& eye_pos, const vec3& view_dir, const vec3& up_vec, double fov_radians);
    vec2 world_to_screen(const vec3& world_pos) const;
    bool is_in_front(const vec3& world_pos) const;
    double get_resolution_x() const { return reso_x; }
    double get_resolution_y() const { return reso_y; }
};
