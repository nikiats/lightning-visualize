#include <SFML/System/FileInputStream.hpp>
#include <SFML/Graphics.hpp>
#include <windows.h>
#include <iostream>
#include <cmath>
#include <filesystem>

#include "interface.h"
#include "lightmanager.h"
#include "lightning.h"
#include "multiframes.h"
#include "scene.h"

using namespace std;

int main(int argc, char** argv) {
    SceneSettings& scene = SceneSettings::instance();

    int w = scene.getWindowWidth();
    int h = scene.getWindowHeight();
    int scale = scene.getScale();

    sf::RenderWindow window(sf::VideoMode({ (unsigned int)(w * scale), (unsigned int)(h * scale) }),
        L"КГ КР: Визуализация облака с явлением молнии");
    HWND hwnd = (HWND)window.getNativeHandle();


    LightManager* light_mgr = LightManager::instance();
    LightningController* lightningController = LightningController::instance();

    lightningController->bolt->setRoot(scene.getLightningStart());
    light_mgr->addLight(scene.getLightPosition(), scene.getLightColor(), scene.getLightIntensity());
    light_mgr->addLight(scene.getLightningStart(), scene.getFlashColor(), 0.0f);

    VolumeRender* renderer = new VolumeRender();
    renderer->set_resolution(w, h);
    renderer->generateVoxelGrid(44);
    renderer->initLighting(scene.getBackgroundColor(), 0, 0);

    sf::Texture texture;
    texture.resize(sf::Vector2u(w, h));

    sf::Sprite sprite(texture);
    sprite.setScale({ (float)scale, (float)scale });

    RenderSettings& settings = RenderSettings::instance();
    settings.setWindow(&window);
    settings.setRenderer(renderer);
    settings.setTexture(&texture);
    settings.setSprite(&sprite);

    SetupUserInterface(hwnd);

    while (window.isOpen())
    {
        while (const std::optional event = window.pollEvent())
            if (event->is<sf::Event::Closed>())
                window.close();

        MSG msg;
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        sf::sleep(sf::milliseconds(10));
    }

    delete renderer;
    return 0;
}

