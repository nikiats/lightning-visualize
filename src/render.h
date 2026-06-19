#pragma once

#include <string>
#include "voxelgrid.h"
#include "noise.h"
#include "projection.h"
#include "scene.h"

using UpdateProgressBarFunc = void (*)(double progress);

class VolumeRender {
public:
    VolumeRender();
    ~VolumeRender();

    void initLighting(vec3 bcol, int quality, int bg);
    void init_camera(vec3 eyep, vec3 vdir, vec3 uvec, double fovy);
    void set_resolution(int width, int height);
    unsigned char* renderToBuffer(UpdateProgressBarFunc updateProgress = nullptr);
    void set_camera_position(vec3 eye_pos);
    void generateVoxelGrid(int seed);
    void compute_light_transmittance();
    void render();
    void set_cloud_color(int rgb, double value);
    void output_cloud();
    VoxelGrid* get_grid();

private:
    vector<VoxelGrid*> v_grids;
    VoxelGrid* v_grid;

    double reso_x, reso_y;
    vec3 midpoint, h_px, v_px;
    vec3 eyep;
    vec3 vdir;
    vec3 uvec;
    double fovy;
    vec3 bcol;
    double step;
    double kapa;
    int quality;
    int background;

    Projection projection;

    void overlay_lightning_segments_bresenham(unsigned char* buffer, double *depths, bool smooth);
    void overlay_light_sources(unsigned char* buffer);
    
    void draw_circle_point(int cx, int cy, unsigned char* buffer,
        const vec3& color, int radius, double alpha);
    void blend_pixel(int x, int y, unsigned char* buffer,
        const vec3& color, double alpha);
    void draw_line_to_buffer(int x0, int y0, int x1, int y1,
        float* buffer, const vec3& color, int thickness, double intensity,
        double depth0, double depth1, double* depths);
    void overlay_lightning_segments_sdf(unsigned char* buffer, double* depths);


    void draw_circle_to_buffer(int cx, int cy, float* buffer,
        const vec3& color, int radius, double intensity);
    std::vector<float> gaussian_blur(const std::vector<float>& input,
        int width, int height, float sigma);
};
