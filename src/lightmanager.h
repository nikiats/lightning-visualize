#pragma once

#include <vector>
#include "math3d.h"

struct Light {
    vec3 position;
    vec3 color;
    float intensity;

    Light(const vec3& pos, const vec3& col, float intens = 1.0f)
        : position(pos), color(col), intensity(intens) {}
};

class LightManager {
private:
    static LightManager* _instance;
    std::vector<Light> lights;

    LightManager() = default;

public:
    static LightManager* instance();

    void addLight(const vec3& position, const vec3& color, float intensity = 1.0f);
    void clear_lights();
    void removeLight(size_t index);

    const std::vector<Light>& get_lights() const;
    size_t get_light_count() const;
    Light& getLight(size_t index);

    void setLightPosition(size_t index, const vec3& position);
    void set_light_color(size_t index, const vec3& color);
    void setLightIntensity(size_t index, float intensity);

    ~LightManager() = default;
};
