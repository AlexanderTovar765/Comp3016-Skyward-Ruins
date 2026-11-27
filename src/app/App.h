#pragma once
#include "core/Window.h"
#include "game/FlyCamera.h"
#include "game/Level.h"
#include "game/LevelGenerator.h"
#include "game/OrbitCamera.h"
#include "game/Player.h"
#include "gfx/Renderer.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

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
// Milestone 2: adds the player (third-person camera, collision, fixed-timestep physics).
// The fly camera stays as a debug view (F2).
// Milestone 2.5: moving platforms (the player rides them) and bounce pads.
class App {
public:
    App(const AppOptions& options, const std::string& resourceRoot);
    int run();

private:
    void generate(uint32_t seed);
    void respawn();
    void handleInput(float dt);
    void updateCamera(float dt);
    PlayerInput gatherPlayerInput();
    void fixedUpdate(float dt);
    RenderScene buildScene(float time, float alpha) const;
    void updateTitle(float frameDt);
    void saveScreenshot(const std::string& path) const;

    AppOptions m_options;

    // This part of the code is for the declaration order matters: the window (GL context) must outlive every GL object.
    Window m_window;
    std::unique_ptr<Renderer> m_renderer;

    JumpPhysics m_physics;
    LevelGenerator m_generator;
    LevelDesc m_level;
    FlyCamera m_camera;      // debug free camera (F2)
    OrbitCamera m_orbit;     // third-person camera that follows the player
    bool m_freeCamera = false;
    bool m_wireframe = false;

    // Player and physics
    Player m_player;
    std::unique_ptr<Level> m_world;         // moves the platforms and keeps their collision boxes
    glm::vec3 m_prevPlayerCentre{0.0f};     // for smooth rendering between physics steps
    glm::vec3 m_checkpoint{0.0f};
    bool m_jumpQueued = false;
    int m_falls = 0;
    int m_frame = 0;

    float m_titleTimer = 0.0f;
    int m_titleFrames = 0;
};

} // This part of the code is for the namespace sr
