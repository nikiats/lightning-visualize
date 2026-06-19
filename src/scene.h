#pragma once
#include <SFML/Graphics.hpp>
#include "render.h"
#include "lightmanager.h"

#include "lightning.h"
#include "multiframes.h"

using UpdateProgressBarFunc = void (*)(double progress);

class RenderSettings {
public:
    static RenderSettings& instance() {
        static RenderSettings instance;
        return instance;
    }

    RenderSettings(const RenderSettings&) = delete;
    void operator=(const RenderSettings&) = delete;

    sf::RenderWindow* getWindow() const { return window; }
    void setWindow(sf::RenderWindow* w) { window = w; }

    VolumeRender* getRenderer() const { return renderer; }
    void setRenderer(VolumeRender* r) { renderer = r; }

    sf::Texture* getTexture() const { return texture; }
    void setTexture(sf::Texture* t) { texture = t; }

    sf::Sprite* getSprite() const { return sprite; }
    void setSprite(sf::Sprite* s) { sprite = s; }

    FramesBuffer& getFramesBuffer() { return framesBuffer; }

private:
    RenderSettings() : window(nullptr), renderer(nullptr), texture(nullptr), sprite(nullptr) {}

    sf::RenderWindow* window;
    VolumeRender* renderer;
    sf::Texture* texture;
    sf::Sprite* sprite;
    FramesBuffer framesBuffer;
};

class SceneSettings {
public:
    static SceneSettings& instance() {
        static SceneSettings s;
        return s;
    }

    SceneSettings(const SceneSettings&) = delete;
    void operator=(const SceneSettings&) = delete;

    int getWindowWidth() const;
    void setWindowWidth(int w);

    double getLightningDuration() const;
    void setLightningDuration(double _lightning_duration);

    int getWindowHeight() const;
    void setWindowHeight(int h);

    int getFrames() const { return frames; };
    void setFrames(int h) { frames = h; LightningController::instance()->setMaxSegmentsStage(LightningController::instance()->getMaxSegmentsStage()); };

    int getScale() const;
    void setScale(int s);

    vec3 getCloudCenter() const;
    void setCloudCenter(const vec3& v);

    vec3 getLightningStart() const;
    void setLightningStart(const vec3& v);

    vec3 getUpVector() const;
    void setUpVector(const vec3& v);

    vec3 getFlashColor() const;
    void setFlashColor(const vec3& v);

    double getFieldOfView() const;
    void setFieldOfView(double fov);

    vec3 getBackgroundColor() const;
    void setBackgroundColor(const vec3& v);

    float getRadius() const;
    void setRadius(float r);

    float getHeight() const;
    void setHeight(float h);

    vec3 getEye() const;
    void setEye(const vec3& v);

    vec3 getDir() const;
    void setDir(const vec3& v);

    vec3 getLightPosition() const;
    void setLightPosition(const vec3& pos);

    vec3 getLightColor() const;
    void setLightColor(const vec3& color);

    float getLightIntensity() const;
    void setLightIntensity(float intensity);

    bool getUseInterpolate() const;
    void setUseInterpolate(bool value);

    bool getUseSmoothing() const;
    void setUseSmoothing(bool value);

private:
    SceneSettings();

    int window_width;
    int window_height;
    int scale;

    int frames;
    double lightning_duration;

    vec3 cloud_center;
    vec3 lightning_start;
    vec3 up_vector;
    double field_of_view;
    vec3 background_color;
    float radius;
    float height;
    vec3 eye;
    vec3 dir;

    vec3 light_color;
    vec3 light_position;
    vec3 flash_color;
    float light_intensity;

    bool useInterpolate;
    bool useSmoothing;
};

void PlayAnimation();

void RenderAnimation(UpdateProgressBarFunc updateProgress = nullptr);

void RenderAnimationAsyncMeasurement(UpdateProgressBarFunc updateProgress = nullptr);

void RenderFrame(UpdateProgressBarFunc updateProgress = nullptr);

unsigned char* RenderFrameAsync(UpdateProgressBarFunc updateProgress);

void RenderFrameSync(unsigned char* pixels);

void RenderAnimationAsync(UpdateProgressBarFunc updateProgress = nullptr);

void RenderAnimationSync();

void RenderAnimationFrameCountMeasurement(UpdateProgressBarFunc updateProgress = nullptr);