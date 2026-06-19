#include "render.h"
#include "raymarch.h"
#include "math3d.h"
#include "lightmanager.h"
#include <fstream>
#include <algorithm>
#include <cmath>

VolumeRender::VolumeRender() {
    reso_x = 640.0;
    reso_y = 480.0;
    step = 0.2;
    kapa = 1.0;
}

VolumeRender::~VolumeRender() {

}

void VolumeRender::initLighting(vec3 bc, int qt, int bg) {
    bcol = bc;
    quality = qt;
    background = bg;
    compute_light_transmittance();
}

void VolumeRender::init_camera(vec3 ep, vec3 vd, vec3 uv, double fy) {
    eyep = ep;
    vdir = vd;
    uvec = uv;
    fovy = fy;
    vec3 a = vdir ^ uvec;
    vec3 b = vdir ^ a;
    midpoint = eyep + vdir;
    h_px = (double)(reso_x / reso_y) * vdir.length() * tan((fovy * 0.5) * Deg2Rad) * a.normalized();
    v_px = vdir.length() * tan((fovy * 0.5) * Deg2Rad) * b.normalized();
}

double smoothstep(double edge0, double edge1, double x) {
    double t = (x - edge0) / (edge1 - edge0);
    if (t < 0.0) t = 0.0;
    if (t > 1.0) t = 1.0;
    return t * t * (3.0 - 2.0 * t);
}

VoxelGrid* generate_voxel_grid_random_V1(int seed) {
    VoxelGrid* grid = new VoxelGrid(0.1, 32, 32, 32, 0);
    Noise* noise = new Noise(0.8, 4, seed);
    vec3 center(grid->get_max_x() * 0.5, grid->get_max_y() * 0.5, grid->get_max_z() * 0.5);
    double max_distance = (vec3(0 + 0.5, 0 + 0.5, 0 + 0.5) - center).length();
    double max_ratio = 1 / max_distance;
    for (int kk = 0; kk < grid->get_max_z(); kk++) {
        for (int jj = 0; jj < grid->get_max_y(); jj++) {
            for (int ii = 0; ii < grid->get_max_x(); ii++) {
                double cloud = noise->perlin_noise_3(ii * grid->get_voxel_size(), jj * grid->get_voxel_size(), kk * grid->get_voxel_size());
                vec3 voxel(vec3(ii + 0.5, jj + 0.5, kk + 0.5));
                double distance = (voxel - center).length();
                double cover = distance * max_ratio + 0.3;
                double sharpness = 0.2;
                double density = 40;
                cloud = cloud - cover;
                if (cloud < 0) cloud = 0;
                cloud = cloud * density;
                cloud = 1.0 - powf(sharpness, cloud);
                grid->set_voxel_density(ii, jj, kk, cloud);
                grid->set_voxel_color(ii, jj, kk, vec3(1, 1, 1));
            }
        }
    }
    delete noise;
    return grid;
}

VoxelGrid* generate_voxel_grid_random_V4(int seed) {
    VoxelGrid* grid = new VoxelGrid(0.1, 64, 32, 32, 0);
    GaussianNoise* gaussian = new GaussianNoise(0.8, seed);
    GaussianNoise* gaussian2 = new GaussianNoise(0.9, seed * seed);
    GaussianNoise* gaussian3 = new GaussianNoise(0.5, seed * seed + 1);
    vec3 center(grid->get_max_x() * 0.5, grid->get_max_y() * 0.5, grid->get_max_z() * 0.5);
    for (int kk = 0; kk < grid->get_max_z(); kk++) {
        for (int jj = 0; jj < grid->get_max_y(); jj++) {
            for (int ii = 0; ii < grid->get_max_x(); ii++) {
                vec3 voxel(ii + 0.5, jj + 0.5, kk + 0.5);
                double dx = (voxel[0] - center[0]) / center[0];
                double dy = (voxel[1] - center[1]) / center[1];
                double dz = (voxel[2] - center[2]) / center[2];
                double cloud = gaussian->gaussian_cloud(dx, dy, dz, 3, 0.7) * 0.7
                    + gaussian2->gaussian_cloud(dx, dy, dz, 3, 0.5) * 0.7;
                +gaussian3->gaussian_cloud(dx, dy, dz, 3, 0.9) * 0.7;
                cloud = cloud * 3;
                if (cloud > 1.0) cloud = 1.0;
                grid->set_voxel_density(ii, jj, kk, cloud);
                grid->set_voxel_color(ii, jj, kk, vec3(1, 1, 1));
            }
        }
    }
    delete gaussian;
    return grid;
}

VoxelGrid* generate_voxel_grid_filled() {
    VoxelGrid* grid = new VoxelGrid(0.1, 64, 32, 32, 0);
    vec3 center(grid->get_max_x() * 0.5, grid->get_max_y() * 0.5, grid->get_max_z() * 0.5);
    for (int kk = 0; kk < grid->get_max_z(); kk++) {
        for (int jj = 0; jj < grid->get_max_y(); jj++) {
            for (int ii = 0; ii < grid->get_max_x(); ii++) {
                double cloud = 1.0;
                grid->set_voxel_density(ii, jj, kk, cloud);
                grid->set_voxel_color(ii, jj, kk, vec3(1, 1, 1));
            }
        }
    }
    return grid;
}

void VolumeRender::generateVoxelGrid(int seed) {
    v_grid = generate_voxel_grid_random_V4(seed);
    //v_grid = generate_voxel_grid_filled();
}

std::vector<vec3> pointsBetween(
    const vec3& a,
    const vec3& b,
    float step,
    bool includeLast = true
)
{
    std::vector<vec3> result;

    vec3 dir = b - a;
    float dist = std::sqrt(dir[0] * dir[0] +
        dir[1] * dir[1] +
        dir[2] * dir[2]);
    if (step <= 0.0f || dist == 0.0f)
        return result;

    vec3 dirNorm = dir * (1.0f / dist);

    result.push_back(a);
    for (float t = step; t < dist; t += step)
        result.push_back(a + dirNorm * t);

    if (includeLast)
        result.push_back(b);

    return result;
}


void VolumeRender::compute_light_transmittance() {
    LightManager* lm = LightManager::instance();

    for (int i = 0; i < lm->get_light_count(); i++)
    {
        const Light& light = lm->getLight(i);

        const double voxel_size = v_grid->get_voxel_size();

        for (int kk = 0; kk < v_grid->get_max_z(); kk++) {
            for (int jj = 0; jj < v_grid->get_max_y(); jj++) {
                for (int ii = 0; ii < v_grid->get_max_x(); ii++) {
                    vec3 orig = v_grid->voxel2world(vec3(ii + 0.5, jj + 0.5, kk + 0.5));
                    vec3 to_light = light.position - orig;
                    double dist_to_light = to_light.length();

                    if (dist_to_light < 1e-6) {
                        v_grid->set_voxel_transmissivity(ii, jj, kk, i, 1.0);
                        continue;
                    }

                    vec3 dir = to_light / dist_to_light;

                    double step = v_grid->get_voxel_size();

                    double transmittance = 1.0;
                    vector<vec3> points = pointsBetween(orig, light.position, step);
                    for (size_t n = 0; n < points.size(); n++) {
                        double rho = v_grid->get_voxel_density(points[n]);
                        if (rho > 0) {
                            transmittance *= exp(-kapa * step * rho);
                        }
                    }

                    v_grid->set_voxel_transmissivity(ii, jj, kk, i, transmittance);
                }
            }
        }
    }
}


void VolumeRender::overlay_light_sources(unsigned char* buffer) {
    LightManager* lightmgr = LightManager::instance();
    const auto& lights = lightmgr->get_lights();
    if (lights.empty()) return;

    double fovy_rad = fovy * M_PI / 180.0;

    for (const Light& light : lights) {
        Projection proj;
        proj.set_resolution(reso_x, reso_y);
        proj.set_camera(eyep, vdir, uvec, fovy_rad);

        if (!proj.is_in_front(light.position)) continue;

        vec2 screen_pos = proj.world_to_screen(light.position);
        if (screen_pos[0] < 0.0 || screen_pos[0] >= reso_x ||
            screen_pos[1] < 0.0 || screen_pos[1] >= reso_y) continue;

        int cx = static_cast<int>(screen_pos[0]);
        int cy = static_cast<int>(screen_pos[1]);

        vec3 marker_color(1.0, 1.0, 0.0);
        draw_circle_point(cx, cy, buffer, marker_color, 8, 0.8);
        draw_circle_point(cx, cy, buffer, marker_color, 4, 1.0);
    }
}

void applyBoxBlur(unsigned char* buffer, int width, int height, int channels, int radius) {
    std::vector<unsigned char> temp(width * height * channels);
    std::memcpy(temp.data(), buffer, width * height * channels);

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            for (int c = 0; c < channels; c++) {
                float sum = 0.0f;
                int count = 0;

                for (int ky = -radius; ky <= radius; ky++) {
                    for (int kx = -radius; kx <= radius; kx++) {
                        int nx = x + kx;
                        int ny = y + ky;

                        if (nx >= 0 && nx < width && ny >= 0 && ny < height) {
                            int idx = (ny * width + nx) * channels + c;
                            sum += temp[idx];
                            count++;
                        }
                    }
                }

                int outIdx = (y * width + x) * channels + c;
                buffer[outIdx] = static_cast<unsigned char>(sum / count);
            }
        }
    }
}

int scaleSegment(double realThickness,
    double depth,
    double fovy_deg,
    int reso_y)
{
    if (depth < 0.01)
        depth = 0.01;

    double fovy_rad = fovy_deg * M_PI / 180.0;
    double f = static_cast<double>(reso_y) / (2.0 * std::tan(fovy_rad / 2.0));

    double pixels = realThickness * (f / depth);

    if (pixels < 1.0)
        pixels = 1.0;

    return static_cast<int>(std::round(pixels));
}

void VolumeRender::overlay_lightning_segments_bresenham(unsigned char* buffer, double* depths, bool smooth) {
    LightningController* lightningController = LightningController::instance();

    double _intensity = lightningController->getLightningIntensity();

    double fovy_rad = fovy * M_PI / 180.0;

    Projection proj;
    proj.set_resolution(reso_x, reso_y);
    proj.set_camera(eyep, vdir, uvec, fovy_rad);

    auto segments = lightningController->bolt->getProjection(proj);
    auto segmentsOriginal = lightningController->bolt->getSegments();

    double core_thickness = 0.1;
    double glow_thickness = 0.3;

    vector<float> glow_buffer(reso_x * reso_y * 3, 0.0f);
    vector<float> core_buffer(reso_x * reso_y * 3, 0.0f);

    vec3 core_color(0.7, 0.5, 0.8);
    vec3 glow_color(0.6, 0.5, 0.9);

    for (int i = 0; i < segments.size(); i++) {
        const auto& segment = segments[i];
        const auto& originalSegment = segmentsOriginal[i];

        double coreScaled = scaleSegment(core_thickness, (eyep - originalSegment.points.first).length(), fovy, reso_y);
        double glowScaled = scaleSegment(glow_thickness, (eyep - originalSegment.points.first).length(), fovy, reso_y);

        int x0 = static_cast<int>(segment.points.first[0]);
        int y0 = static_cast<int>(segment.points.first[1]);
        int x1 = static_cast<int>(segment.points.second[0]);
        int y1 = static_cast<int>(segment.points.second[1]);

        if (x0 < 0 || x0 >= (int)reso_x || y0 < 0 || y0 >= (int)reso_y ||
            x1 < 0 || x1 >= (int)reso_x || y1 < 0 || y1 >= (int)reso_y) continue;

        vec3 p0_world = originalSegment.points.first;
        vec3 p1_world = originalSegment.points.second;

        double depth0 = (p0_world - eyep).length();
        double depth1 = (p1_world - eyep).length();

        double intensity = segment.intensity;
        draw_line_to_buffer(x0, y0, x1, y1, core_buffer.data(), core_color, coreScaled, intensity * _intensity * 0.98, depth0, depth1, depths);
        draw_line_to_buffer(x0, y0, x1, y1, glow_buffer.data(), glow_color, glowScaled * 2, intensity * _intensity * 0.02, depth0, depth1, depths);
        draw_line_to_buffer(x0, y0, x1, y1, glow_buffer.data(), glow_color, glowScaled, intensity * _intensity * 0.02, depth0, depth1, depths);
        draw_line_to_buffer(x0, y0, x1, y1, glow_buffer.data(), glow_color, glowScaled * 2, intensity * _intensity * 0.005, depth0, depth1, depths);
        draw_line_to_buffer(x0, y0, x1, y1, glow_buffer.data(), glow_color, glowScaled * 4, intensity * _intensity * 0.001, depth0, depth1, depths);
    }

    vector<unsigned char> lightning_buffer(reso_x * reso_y * 3, 0);

    for (size_t i = 0; i < reso_x * reso_y; i++) {
        float r = core_buffer[i * 3 + 0] + glow_buffer[i * 3 + 0] * 1.2f;
        float g = core_buffer[i * 3 + 1] + glow_buffer[i * 3 + 1] * 1.2f;
        float b = core_buffer[i * 3 + 2] + glow_buffer[i * 3 + 2] * 1.2f;

        lightning_buffer[i * 3 + 0] = min(255, static_cast<int>(r * 255.0f));
        lightning_buffer[i * 3 + 1] = min(255, static_cast<int>(g * 255.0f));
        lightning_buffer[i * 3 + 2] = min(255, static_cast<int>(b * 255.0f));
    }

    if (SceneSettings::instance().getUseSmoothing()) {
        applyBoxBlur(lightning_buffer.data(), reso_x, reso_y, 3, 1);
    }

    for (size_t i = 0; i < reso_x * reso_y; i++) {
        buffer[i * 3 + 0] = min(255, buffer[i * 3 + 0] + lightning_buffer[i * 3 + 0]);
        buffer[i * 3 + 1] = min(255, buffer[i * 3 + 1] + lightning_buffer[i * 3 + 1]);
        buffer[i * 3 + 2] = min(255, buffer[i * 3 + 2] + lightning_buffer[i * 3 + 2]);
    }
}

void VolumeRender::draw_line_to_buffer(int x0, int y0, int x1, int y1,
    float* buffer, const vec3& color, int thickness, double intensity, double depth0, double depth1, double* depths) {
    int dx = x1 - x0;
    int dy = y1 - y0;
    int steps = max(abs(dx), abs(dy));

    if (steps == 0) 
    {
        draw_circle_to_buffer(x0, y0, buffer, color, thickness, intensity);
        return;
    }

    double x_inc = static_cast<double>(dx) / steps;
    double y_inc = static_cast<double>(dy) / steps;
    double x = x0;
    double y = y0;

    for (int i = 0; i <= steps; i++) 
    {
        int px = static_cast<int>(std::round(x));
        int py = static_cast<int>(std::round(y));

        double t = static_cast<double>(i) / steps;
        double current_depth = depth0 * (1.0 - t) + depth1 * t;
        if (current_depth > depths[py * static_cast<int>(round(reso_x)) + px])
            continue;

        draw_circle_to_buffer(px, py, buffer, color, thickness, intensity);
        x += x_inc;
        y += y_inc;
    }
}

void VolumeRender::draw_circle_to_buffer(int cx, int cy, float* buffer,
    const vec3& color, int radius, double intensity) {
    for (int dy = -radius; dy <= radius; dy++) {
        for (int dx = -radius; dx <= radius; dx++) {
            int px = cx + dx;
            int py = cy + dy;
            if (px < 0 || px >= (int)reso_x || py < 0 || py >= (int)reso_y) continue;

            double dist = std::sqrt(dx * dx + dy * dy);
            if (dist > radius) continue;

            double falloff = 1.0 - (dist / radius);
            double alpha = falloff * intensity;

            size_t idx = (py * reso_x + px) * 3;
            buffer[idx + 0] += color[0] * alpha;
            buffer[idx + 1] += color[1] * alpha;
            buffer[idx + 2] += color[2] * alpha;
        }
    }
}

void VolumeRender::draw_circle_point(int cx, int cy, unsigned char* buffer,
    const vec3& color, int radius, double alpha) {
    int r_squared = radius * radius;

    for (int dy = -radius; dy <= radius; dy++) {
        for (int dx = -radius; dx <= radius; dx++) {
            if (dx * dx + dy * dy <= r_squared) {
                int px = cx + dx;
                int py = cy + dy;

                if (px >= 0 && px < reso_x && py >= 0 && py < reso_y) {
                    double dist = std::sqrt(dx * dx + dy * dy);
                    double falloff = 1.0 - (dist / radius);
                    if (falloff < 0) falloff = 0;

                    double final_alpha = alpha * falloff;
                    blend_pixel(px, py, buffer, color, final_alpha);
                }
            }
        }
    }
}

void VolumeRender::blend_pixel(int x, int y, unsigned char* buffer,
    const vec3& color, double alpha) {
    int index = (static_cast<int>(reso_x) * y + x) * 3;

    double current_r = buffer[index + 0] / 255.0;
    double current_g = buffer[index + 1] / 255.0;
    double current_b = buffer[index + 2] / 255.0;

    double blended_r = current_r * (1.0 - alpha) + color[0] * alpha;
    double blended_g = current_g * (1.0 - alpha) + color[1] * alpha;
    double blended_b = current_b * (1.0 - alpha) + color[2] * alpha;

    if (blended_r > 1.0) blended_r = 1.0;
    if (blended_g > 1.0) blended_g = 1.0;
    if (blended_b > 1.0) blended_b = 1.0;

    buffer[index + 0] = static_cast<unsigned char>(blended_r * 255.0);
    buffer[index + 1] = static_cast<unsigned char>(blended_g * 255.0);
    buffer[index + 2] = static_cast<unsigned char>(blended_b * 255.0);
}

unsigned char* VolumeRender::renderToBuffer(UpdateProgressBarFunc updateProgress) {
    double percent = 0;

    int size = 3 * reso_x * reso_y;
    static unsigned char *output = nullptr;
    if (output == nullptr) {
        output = new unsigned char[size];
    }

    static double *cloud_depths = new double[reso_x * reso_y];
    for (int i = 0; i < reso_x * reso_y; i++)
    {
        cloud_depths[i] = 1e5;
    }

    const int qualityThreshold = 4;
    
    LightManager* light_mgr = LightManager::instance();
    const auto& lights = light_mgr->get_lights();

    vec3 current_bcol = bcol;
    vec3 bg_gradient = vec3(0.2, 0.14, 0.14);
    double bg_ratio = 1.0 / reso_y;

    for (int y = 0; y < reso_y; y++) 
    {
        vec3 row_bg_color = bcol + bg_gradient * bg_ratio * y;
        for (int x = 0; x < reso_x; x++) 
        {
            int index = (reso_x * y + x) * 3;
            output[index + 0] = row_bg_color[0] * 255.0;
            output[index + 1] = row_bg_color[1] * 255.0;
            output[index + 2] = row_bg_color[2] * 255.0;
        }
    }

    bool trilinearInterpolate = SceneSettings::instance().getUseInterpolate();

    for (int y = 0; y < reso_y; y++) 
    {
        if (updateProgress != nullptr && y % static_cast<int>(reso_y / 100) == 0)
        {
            percent += 1;
            updateProgress(percent);
        }

        vec3 row_bg_color = bcol + bg_gradient * bg_ratio * y;
        for (int x = 0; x < reso_x; x++) 
        {
            vec3 orig = midpoint + (2.0 * (double)(x / (reso_x - 1)) - 1) * h_px +
                (2.0 * (double)(y / (reso_y - 1)) - 1) * v_px;
            vec3 dir = (orig - eyep).normalize();
            vec3 color(0.0, 0.0, 0.0);
            std::vector<vec3> points;
            march_ray(orig, dir, v_grid, step, points);

            if (points.size() > 1) {
                double transmittance = 1;

                for (size_t n = 0; n < points.size(); n++) {
                    double rho;
                    if (!trilinearInterpolate)
                        rho = v_grid->get_voxel_density(points[n]);
                    else
                        rho = v_grid->interp_voxel_density(points[n]);

                    if (rho > 0) {
                        vec3 rgb(0.0, 0.0, 0.0);

                        for (size_t light_idx = 0; light_idx < lights.size(); light_idx++) {
                            const auto& light = lights[light_idx];
                            vec3 light_col = light.color * light.intensity;

                            vec3 voxel_color = v_grid->get_voxel_color(points[n]);

                            double q;
                            if (!trilinearInterpolate)
                                q = v_grid->get_voxel_transmissivity(points[n], light_idx);
                            else
                                q = v_grid->interp_voxel_transmissivity(points[n], light_idx);

                            rgb += prod(voxel_color, light_col) * q;
                        }

                        double deltaT = exp(-kapa * step * rho);

                        color += (1 - deltaT) / kapa * rgb * transmittance;

                        transmittance *= deltaT;

                        if (transmittance < 1e-6)
                            break;
                    }
                }
                if (transmittance < 0.5)
                {
                    cloud_depths[y * static_cast<int>(round(reso_x)) + x] = (points[0] - eyep).length();
                }
                color += row_bg_color * transmittance;
            }
            else {
                color = row_bg_color;
            }

            if (color[0] > 1) color[0] = 1;
            if (color[1] > 1) color[1] = 1;
            if (color[2] > 1) color[2] = 1;

            int index = (reso_x * y + x) * 3;
            int bg_r = output[index + 0];
            int bg_g = output[index + 1];
            int bg_b = output[index + 2];

            double bg_r_norm = bg_r / 255.0;
            double bg_g_norm = bg_g / 255.0;
            double bg_b_norm = bg_b / 255.0;

            double cloud_alpha = 1.0;
            if (points.size() <= 1) {
                cloud_alpha = 0.0;
            }
            else {
                double total_density = 0.0;
                for (size_t n = 0; n < points.size(); n++) {
                    double rho;
                    if (quality < qualityThreshold)
                        rho = v_grid->get_voxel_density(points[n]);
                    else
                        rho = v_grid->interp_voxel_density(points[n]);
                    total_density += rho;
                }
                cloud_alpha = std::min(1.0, total_density * 0.1);
            }

            double final_r = bg_r_norm * (1.0 - cloud_alpha) + color[0] * cloud_alpha;
            double final_g = bg_g_norm * (1.0 - cloud_alpha) + color[1] * cloud_alpha;
            double final_b = bg_b_norm * (1.0 - cloud_alpha) + color[2] * cloud_alpha;

            if (final_r > 1.0) final_r = 1.0;
            if (final_g > 1.0) final_g = 1.0;
            if (final_b > 1.0) final_b = 1.0;

            output[index + 0] = final_r * 255.0;
            output[index + 1] = final_g * 255.0;
            output[index + 2] = final_b * 255.0;
        }
    }

    overlay_lightning_segments_bresenham(output, cloud_depths, false);
    return output;
}

void VolumeRender::render() {
    unsigned char* output = renderToBuffer();
    std::ofstream ppm_file("output.ppm", std::ios::binary);
    ppm_file << "P6\n" << (int)reso_x << " " << (int)reso_y << "\n255\n";
    for (int y = reso_y - 1; y >= 0; y--) {
        for (int x = 0; x < reso_x; x++) {
            int index = (reso_x * y + x) * 3;
            ppm_file.write((char*)&output[index], 3);
        }
    }
    ppm_file.close();
}

void VolumeRender::set_resolution(int width, int height) {
    reso_x = width;
    reso_y = height;
}

void VolumeRender::set_camera_position(vec3 eye_pos) {
    eyep = eye_pos;
    midpoint = eyep + vdir;
}

void VolumeRender::set_cloud_color(int rgb, double value) {
    for (int kk = 0; kk < v_grid->get_max_z(); kk++) {
        for (int jj = 0; jj < v_grid->get_max_y(); jj++) {
            for (int ii = 0; ii < v_grid->get_max_x(); ii++) {
                vec3 col = v_grid->get_voxel_color(ii, jj, kk);
                col[rgb] += value;
                if (col[0] < 0) col[0] = 0; if (col[1] < 0) col[1] = 0; if (col[2] < 0) col[2] = 0;
                if (col[0] > 1) col[0] = 1; if (col[1] > 1) col[1] = 1; if (col[2] > 1) col[2] = 1;
                v_grid->set_voxel_color(ii, jj, kk, col);
            }
        }
    }
}

void VolumeRender::output_cloud() {
    std::ofstream outfile("output.txt");
    outfile << v_grid->get_voxel_size() << std::endl;
    outfile << v_grid->get_max_x() << " " << v_grid->get_max_y() << " " << v_grid->get_max_z() << std::endl;
    outfile << v_grid->get_default_density() << std::endl;
    for (int kk = 0; kk < v_grid->get_max_z(); kk++) {
        for (int jj = 0; jj < v_grid->get_max_y(); jj++) {
            for (int ii = 0; ii < v_grid->get_max_x(); ii++) {
                outfile << v_grid->get_voxel_density(ii, jj, kk) << std::endl;
            }
        }
    }
    outfile.close();
}

VoxelGrid* VolumeRender::get_grid() {
    return v_grid;
}