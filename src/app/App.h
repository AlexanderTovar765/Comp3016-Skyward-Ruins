#pragma once
#include "core/Window.h"
#include "game/FlyCamera.h"
#include "game/LevelGenerator.h"
#include "gfx/Renderer.h"

#include <cstdint>
#include <memory>
#include <string>

namespace sr {

struct AppOptions {
    uint32_t seed = 1;
    int width = 1280;
    int height = 720;
    bool vsync = true;
    // This part of the code is for the automated smoke test: render N frames, optionally save a screenshot, exit.
    int smokeTestFrames = 0;
    std::string screenshotPath;
};

//This part of the code is for myself declaring Milestone 1: generate a level from a seed and lets you fly around it.
class App {
public:
    App(const AppOptions& options, const std::string& resourceRoot);
    int run();

private:
    void generate(uint32_t seed);
    void handleInput(float dt);
    RenderScene buildScene(float time) const;
    void updateTitle(float frameDt);
    void saveScreenshot(const std::string& path) const;

    AppOptions m_options;

    // This part of the code is for the declaration order matters: the window (GL context) must outlive every GL object.
    Window m_window;
    std::unique_ptr<Renderer> m_renderer;

    JumpPhysics m_physics;
    LevelGenerator m_generator;
    LevelDesc m_level;
    FlyCamera m_camera;
    bool m_wireframe = false;

    float m_titleTimer = 0.0f;
    int m_titleFrames = 0;
};

} // This part of the code is for the namespace sr
