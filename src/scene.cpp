#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "scene.h"
#include <SFML/Graphics.hpp>
#include "multiframes.h"

SceneSettings::SceneSettings() {
    window_width = 800;
    window_height = 400;
    scale = 2;

    cloud_center = vec3(3.2, 1.6, 1.6);
    lightning_start = vec3(3.2f, 3.2f, 1.6f);
    up_vector = vec3(0.0, 1.0, 0.0);
    field_of_view = 78.0;
    background_color = vec3(0.3, 0.3, 0.4);
    radius = 9.6f;
    height = 6.0f;

    light_color = vec3(1.0, 1.0, 1.0);
    light_position = vec3(3.2f - 10, -6.0f, 1.6f);
    light_intensity = 1.0f;
    flash_color = vec3(0.8, 0.8, 1.0);

    lightning_duration = 1.0;
    frames = 10;

    useInterpolate = false;
    useSmoothing = false;

    eye = cloud_center + vec3(radius, 0, radius);
    dir = (cloud_center - eye).normalize();
    //dir[1] = 0;
}

int SceneSettings::getWindowWidth() const { return window_width; }
void SceneSettings::setWindowWidth(int w) { window_width = w; }

double SceneSettings::getLightningDuration() const { return lightning_duration; }
void SceneSettings::setLightningDuration(double _lightning_duration) { lightning_duration = _lightning_duration; }

int SceneSettings::getWindowHeight() const { return window_height; }
void SceneSettings::setWindowHeight(int h) { window_height = h; }

int SceneSettings::getScale() const { return scale; }
void SceneSettings::setScale(int s) { scale = s; }

vec3 SceneSettings::getCloudCenter() const { return cloud_center; }
void SceneSettings::setCloudCenter(const vec3& v) { cloud_center = v; }

vec3 SceneSettings::getLightningStart() const { return lightning_start; }
void SceneSettings::setLightningStart(const vec3& v) { lightning_start = v; }

vec3 SceneSettings::getUpVector() const { return up_vector; }
void SceneSettings::setUpVector(const vec3& v) { up_vector = v; }

double SceneSettings::getFieldOfView() const { return field_of_view; }
void SceneSettings::setFieldOfView(double fov) { field_of_view = fov; }

vec3 SceneSettings::getBackgroundColor() const { return background_color; }
void SceneSettings::setBackgroundColor(const vec3& v) { background_color = v; }

float SceneSettings::getRadius() const { return radius; }
void SceneSettings::setRadius(float r) { radius = r; }

float SceneSettings::getHeight() const { return height; }
void SceneSettings::setHeight(float h) { height = h; }

vec3 SceneSettings::getEye() const { return eye; }
void SceneSettings::setEye(const vec3& v) { eye = v; setDir((getCloudCenter() - eye).normalize()); }

vec3 SceneSettings::getDir() const { return dir; }
void SceneSettings::setDir(const vec3& v) { dir = v; }

vec3 SceneSettings::getLightColor() const { return light_color; }
void SceneSettings::setLightColor(const vec3& color) { light_color = color; }

vec3 SceneSettings::getFlashColor() const { return flash_color; }
void SceneSettings::setFlashColor(const vec3& color) { flash_color = color; }

vec3 SceneSettings::getLightPosition() const { return light_position; }
void SceneSettings::setLightPosition(const vec3& pos) {
    light_position = pos;
    LightManager::instance()->setLightPosition(0, pos);
    RenderSettings::instance().getRenderer()->initLighting(getBackgroundColor(), 0, 0);
}

float SceneSettings::getLightIntensity() const { return light_intensity; }
void SceneSettings::setLightIntensity(float intensity) { light_intensity = intensity; }

bool SceneSettings::getUseInterpolate() const { return useInterpolate; }
void SceneSettings::setUseInterpolate(bool value) { useInterpolate = value; }

bool SceneSettings::getUseSmoothing() const { return useSmoothing; }
void SceneSettings::setUseSmoothing(bool value) { useSmoothing = value; }

void RenderAnimationAsync(UpdateProgressBarFunc updateProgress) {
    RenderSettings& settings = RenderSettings::instance();
    VolumeRender* renderer = settings.getRenderer();
    SceneSettings& scene = SceneSettings::instance();

    LightManager* light_mgr = LightManager::instance();
    LightningController* lightningController = LightningController::instance();

    renderer->init_camera(scene.getEye(), scene.getDir(), scene.getUpVector(), scene.getFieldOfView());

    int w = scene.getWindowWidth();
    int h = scene.getWindowHeight();

    settings.getFramesBuffer().clear();

    lightningController->resetStage();
    int i = 0;
    double total_time = 0;
    while (i < scene.getFrames())
    {
        LARGE_INTEGER frame_start, frame_end;
        QueryPerformanceCounter(&frame_start);

        double percent = 100.0 * (double)i / scene.getFrames();
        if (updateProgress)
            updateProgress(percent);

        unsigned char* pixels = renderer->renderToBuffer();
        settings.getFramesBuffer().addFrame(pixels, w * h);

        QueryPerformanceCounter(&frame_end);
        LARGE_INTEGER freq;
        QueryPerformanceFrequency(&freq);
        double frame_time = (double)(frame_end.QuadPart - frame_start.QuadPart) * 1000.0 / freq.QuadPart;
        total_time += frame_time;

        std::cout << "Frame " << i << " render time: " << std::fixed << std::setprecision(3)
            << frame_time << " ms" << std::endl;

        lightningController->incrementStage();
        light_mgr->setLightIntensity(1, lightningController->getFlashIntensity());
        ++i;
    }

    cout << "Total: " << total_time << endl;
}

void RenderAnimationAsyncMeasurement(UpdateProgressBarFunc updateProgress) {
    const int NUM_MEASUREMENTS = 5;

    RenderSettings& settings = RenderSettings::instance();
    VolumeRender* renderer = settings.getRenderer();
    SceneSettings& scene = SceneSettings::instance();
    LightManager* light_mgr = LightManager::instance();
    LightningController* lightningController = LightningController::instance();

    renderer->init_camera(scene.getEye(), scene.getDir(), scene.getUpVector(), scene.getFieldOfView());

    int w = scene.getWindowWidth();
    int h = scene.getWindowHeight();

    //lightningController->generate();

    bool original_interpolate = scene.getUseInterpolate();
    bool original_smoothing = scene.getUseSmoothing();
    int original_frames = scene.getFrames();

    const char* config_names[4] = {
        "Interpolate=false, Smoothing=false",
        "Interpolate=true,  Smoothing=false",
        "Interpolate=false, Smoothing=true",
        "Interpolate=true,  Smoothing=true"
    };

    bool configs[4][2] = {
        {false, false},
        {true,  false},
        {false, true},
        {true,  true}
    };

    std::cout << "\n=== Async Lightning Performance Measurement ===" << std::endl;
    std::cout << "Using single generated lightning" << std::endl;
    std::cout << "Averaging over " << NUM_MEASUREMENTS << " measurements per configuration" << std::endl;

    const int total_tests = 4;
    int current_test = 0;

    LARGE_INTEGER freq;
    QueryPerformanceFrequency(&freq);

    for (int config_idx = 0; config_idx < 4; ++config_idx) {
        scene.setUseInterpolate(configs[config_idx][0]);
        scene.setUseSmoothing(configs[config_idx][1]);
        scene.setFrames(original_frames);

        std::cout << "--- Configuration: " << config_names[config_idx] << " ---" << std::endl;

        std::vector<double> frame_times(original_frames, 0.0);

        for (int measurement = 0; measurement < NUM_MEASUREMENTS; ++measurement) {
            lightningController->resetStage();

            int i = 0;
            while (i < original_frames) {
                LARGE_INTEGER frame_start, frame_end;
                QueryPerformanceCounter(&frame_start);

                renderer->renderToBuffer();

                QueryPerformanceCounter(&frame_end);
                double frame_time = (double)(frame_end.QuadPart - frame_start.QuadPart) * 1000.0 / freq.QuadPart;

                frame_times[i] += frame_time;

                lightningController->incrementStage();
                light_mgr->setLightIntensity(1, lightningController->getFlashIntensity());
                ++i;
            }
        }

        std::cout << "  Average frame times (across " << NUM_MEASUREMENTS << " measurements):" << std::endl;
        for (int i = 0; i < original_frames; ++i) {
            double avg_time = frame_times[i] / NUM_MEASUREMENTS;
            std::cout << "    Frame " << std::setw(2) << i << ": " << std::fixed << std::setprecision(3)
                << avg_time << " ms" << std::endl;
        }
        std::cout << std::endl;

        ++current_test;
        if (updateProgress) {
            double percent = 100.0 * current_test / total_tests;
            updateProgress(percent);
        }
    }

    scene.setUseInterpolate(original_interpolate);
    scene.setUseSmoothing(original_smoothing);
    scene.setFrames(original_frames);

    std::cout << "=== Async Measurement Complete ===" << std::endl;
}


void RenderAnimationSync() {
    PlayAnimation();
}

void RenderAnimation(UpdateProgressBarFunc updateProgress)
{
    RenderSettings& settings = RenderSettings::instance();
    VolumeRender* renderer = settings.getRenderer();
    SceneSettings& scene = SceneSettings::instance();

    LightManager* light_mgr = LightManager::instance();
    LightningController* lightningController = LightningController::instance();

    renderer->init_camera(scene.getEye(), scene.getDir(), scene.getUpVector(), scene.getFieldOfView());

    int w = scene.getWindowWidth();
    int h = scene.getWindowHeight();

    FramesBuffer& fb = settings.getFramesBuffer();

    fb.clear();

    lightningController->resetStage();
    int iterations = lightningController->getMaxStage() / lightningController->getStep() + 1;
    int i = 0;
    while (lightningController->getStage() <= lightningController->getMaxStage())
    {
        double percent = static_cast<double>(i) / iterations;
        if (updateProgress)
            updateProgress(percent);

        unsigned char* pixels = renderer->renderToBuffer();
        fb.addFrame(pixels, w * h);

        lightningController->incrementStage();
        light_mgr->setLightIntensity(1, lightningController->getFlashIntensity());

        i++;
    }

    PlayAnimation();
}

void PlayAnimation()
{
    SceneSettings& scene = SceneSettings::instance();
    int w = scene.getWindowWidth();
    int h = scene.getWindowHeight();

    RenderSettings& settings = RenderSettings::instance();
    FramesBuffer& fb = settings.getFramesBuffer();
    VolumeRender* renderer = settings.getRenderer();
    sf::Texture* texture = settings.getTexture();
    sf::RenderWindow* window = settings.getWindow();
    sf::Sprite* sprite = settings.getSprite();

    int delay = 1000.0 * scene.getLightningDuration() / fb.frames.size();

    for (auto& buffer : fb.frames)
    {
        sf::Image image;
        image.resize(sf::Vector2u(w, h));

        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                int idx = (y * w + x) * 3;
                int flipped_y = h - 1 - y;

                image.setPixel(
                    sf::Vector2u(x, flipped_y),
                    sf::Color(buffer[idx], buffer[idx + 1], buffer[idx + 2])
                );
            }
        }

        texture->update(image);

        window->clear();
        window->draw(*sprite);
        window->display();

        sf::sleep(sf::milliseconds(delay));
    }
}

void RenderFrame(UpdateProgressBarFunc updateProgress) {
    SceneSettings& scene = SceneSettings::instance();
    RenderSettings& settings = RenderSettings::instance();

    LightManager* light_mgr = LightManager::instance();
    LightningController* lightningController = LightningController::instance();

    VolumeRender* renderer = settings.getRenderer();
    sf::Texture* texture = settings.getTexture();
    sf::RenderWindow* window = settings.getWindow();
    sf::Sprite* sprite = settings.getSprite();

    renderer->init_camera(scene.getEye(), scene.getDir(), scene.getUpVector(), scene.getFieldOfView());

    unsigned char* pixels = renderer->renderToBuffer(updateProgress);

    int w = scene.getWindowWidth();
    int h = scene.getWindowHeight();

    sf::Image image;
    image.resize(sf::Vector2u(w, h));

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            int idx = (y * w + x) * 3;
            int flipped_y = h - 1 - y;

            image.setPixel(
                sf::Vector2u(x, flipped_y),
                sf::Color(pixels[idx], pixels[idx + 1], pixels[idx + 2])
            );
        }
    }

    texture->update(image);

    window->clear();
    window->draw(*sprite);
    window->display();
}

unsigned char* RenderFrameAsync(UpdateProgressBarFunc updateProgress) {
    SceneSettings& scene = SceneSettings::instance();
    RenderSettings& settings = RenderSettings::instance();

    VolumeRender* renderer = settings.getRenderer();

    renderer->init_camera(scene.getEye(), scene.getDir(), scene.getUpVector(), scene.getFieldOfView());

    unsigned char* pixels = renderer->renderToBuffer(updateProgress);

    return pixels;
}

void RenderFrameSync(unsigned char* pixels) {
    SceneSettings& scene = SceneSettings::instance();
    RenderSettings& settings = RenderSettings::instance();

    int w = scene.getWindowWidth();
    int h = scene.getWindowHeight();

    sf::Texture* texture = settings.getTexture();
    sf::RenderWindow* window = settings.getWindow();
    sf::Sprite* sprite = settings.getSprite();

    sf::Image image;
    image.resize(sf::Vector2u(w, h));

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            int idx = (y * w + x) * 3;
            int flipped_y = h - 1 - y;

            image.setPixel(
                sf::Vector2u(x, flipped_y),
                sf::Color(pixels[idx], pixels[idx + 1], pixels[idx + 2])
            );
        }
    }

    texture->update(image);

    window->clear();
    window->draw(*sprite);
    window->display();
}

void RenderAnimationFrameCountMeasurement(UpdateProgressBarFunc updateProgress) {
    const int MIN_FRAMES = 3;
    const int MAX_FRAMES = 20;
    const int NUM_EXPERIMENTS = 5;

    RenderSettings& settings = RenderSettings::instance();
    VolumeRender* renderer = settings.getRenderer();
    SceneSettings& scene = SceneSettings::instance();
    LightManager* light_mgr = LightManager::instance();
    LightningController* lightningController = LightningController::instance();

    renderer->init_camera(scene.getEye(), scene.getDir(), scene.getUpVector(), scene.getFieldOfView());

    int w = scene.getWindowWidth();
    int h = scene.getWindowHeight();

    //lightningController->generate();

    bool original_interpolate = scene.getUseInterpolate();
    bool original_smoothing = scene.getUseSmoothing();
    int original_frames = scene.getFrames();

    const char* config_names[4] = {
        "Interpolate=false, Smoothing=false",
        "Interpolate=true,  Smoothing=false",
        "Interpolate=false, Smoothing=true",
        "Interpolate=true,  Smoothing=true"
    };

    bool configs[4][2] = {
        {false, false},
        {true,  false},
        {false, true},
        {true,  true}
    };

    std::cout << "\n=== Frame Count Performance Measurement ===" << std::endl;
    std::cout << "Testing frame counts from " << MIN_FRAMES << " to " << MAX_FRAMES << std::endl;
    std::cout << "Using single generated lightning" << std::endl;
    std::cout << "Averaging over " << NUM_EXPERIMENTS << " experiments per configuration" << std::endl;

    int total_tests = 4 * (MAX_FRAMES - MIN_FRAMES + 1);
    int current_test = 0;

    for (int config_idx = 0; config_idx < 4; ++config_idx) {
        scene.setUseInterpolate(configs[config_idx][0]);
        scene.setUseSmoothing(configs[config_idx][1]);

        std::cout << "\n--- Configuration: " << config_names[config_idx] << " ---" << std::endl;

        for (int frame_count = MIN_FRAMES; frame_count <= MAX_FRAMES; ++frame_count) {
            scene.setFrames(frame_count);

            double total_time_sum = 0.0;

            for (int exp = 0; exp < NUM_EXPERIMENTS; ++exp) {
                lightningController->resetStage();

                LARGE_INTEGER start_time, end_time, freq;
                QueryPerformanceFrequency(&freq);
                QueryPerformanceCounter(&start_time);

                int i = 0;
                while (i < frame_count) {
                    renderer->renderToBuffer();

                    lightningController->incrementStage();
                    light_mgr->setLightIntensity(1, lightningController->getFlashIntensity());
                    ++i;
                }

                QueryPerformanceCounter(&end_time);
                double single_time = (double)(end_time.QuadPart - start_time.QuadPart) * 1000.0 / freq.QuadPart;
                total_time_sum += single_time;
            }

            double avg_time = total_time_sum / NUM_EXPERIMENTS;

            std::cout << "Frames: " << std::setw(2) << frame_count
                << " | Avg time (" << NUM_EXPERIMENTS << " exp): " << std::fixed << std::setprecision(3)
                << avg_time << " ms" << std::endl;

            ++current_test;
            if (updateProgress) {
                double percent = 100.0 * current_test / total_tests;
                updateProgress(percent);
            }
        }
    }

    scene.setUseInterpolate(original_interpolate);
    scene.setUseSmoothing(original_smoothing);
    scene.setFrames(original_frames);

    std::cout << "\n=== Measurement Complete ===" << std::endl;
}
