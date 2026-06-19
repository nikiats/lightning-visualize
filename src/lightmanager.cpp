#include "lightmanager.h"
#include <stdexcept>

LightManager* LightManager::_instance = nullptr;

LightManager* LightManager::instance() {
    if (_instance == nullptr) {
        _instance = new LightManager();
    }
    return _instance;
}

void LightManager::addLight(const vec3& position, const vec3& color, float intensity) {
    lights.emplace_back(position, color, intensity);
}

void LightManager::clear_lights() {
    lights.clear();
}

void LightManager::removeLight(size_t index) {
    if (index < lights.size()) {
        lights.erase(lights.begin() + index);
    }
}

const std::vector<Light>& LightManager::get_lights() const {
    return lights;
}

size_t LightManager::get_light_count() const {
    return lights.size();
}

Light& LightManager::getLight(size_t index) {
    if (index >= lights.size()) {
        throw std::out_of_range("Light index out of range");
    }
    return lights[index];
}

void LightManager::setLightPosition(size_t index, const vec3& position) {
    if (index < lights.size()) {
        lights[index].position = position;
    }
}

void LightManager::set_light_color(size_t index, const vec3& color) {
    if (index < lights.size()) {
        lights[index].color = color;
    }
}

void LightManager::setLightIntensity(size_t index, float intensity) {
    if (index < lights.size()) {
        lights[index].intensity = intensity;
    }
}
