#pragma once
#include "audio/Audio.h"
#include "core/Window.h"
#include "game/FlyCamera.h"
#include "game/Level.h"
#include "game/LevelGenerator.h"
#include "game/OrbitCamera.h"
#include "game/Player.h"
#include "game/HighScores.h"
#include "game/Decor.h"
#include "game/Lighthouse.h"
#include "game/Pendulum.h"
#include "game/RunState.h"
#include "gfx/Renderer.h"
#include "gfx/UiRenderer.h"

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
    int startLevel = 1; // --level N: start the run further in, to try the later platform types
    std::string highScoreFile; // where the high-score table is saved (default: next to the game's resources)
    // Which screen to start on: "title" (default), "instructions" or "game".
    // Smoke tests start in the game unless a screen is given.
    std::string startScreen;
};

//This part of the code is for myself declaring Milestone 1: generate a level from a seed and lets you fly around it.
// Milestone 2: adds the player (third-person camera, collision, fixed-timestep physics).
// The fly camera stays as a debug view (F2).
// Milestone 2.5: moving platforms (the player rides them) and bounce pads.
// Milestone 3: crystals to collect, an exit portal that opens when all are collected, and winning.
// Also: a title screen and an instructions screen before the game.
// Milestone 4: shadows, terrain and textures, and Assimp models for the robot, crystals and portal.
// Milestone 5: instancing and frustum culling, the in-game HUD, irrKlang sound and squash & stretch.
// Playtest round 1: 3 lives and a score (levels cleared), game over, new platform types that
// appear as the score rises, bonus side paths with extra lives, a sea of clouds instead of
// the ground, and the camera turned to face the way forward after a restart or a fall.
class App {
public:
    App(const AppOptions& options, const std::string& resourceRoot);
    int run();

private:
    void generate(uint32_t seed);
    void startRun(uint32_t seed);
    void respawn();
    void faceForward();
    void showMessage(const std::string& text, bool good);
    void gameOver();
    std::string topScoreText() const; // "ABC  7" for the title screen
    void handleNameEntry(const Input& in);
    void handleInput(float dt);
    void handleMenuInput();
    void enterScreen(int screen);
    void updateCamera(float dt);
    PlayerInput gatherPlayerInput();
    void fixedUpdate(float dt);
    RenderScene buildScene(float time, float alpha) const;
    // `lanternModel` is the lantern's transform this frame, so the carried light can sit inside it.
    void addPickupsAndLighthouse(RenderScene& scene, const glm::mat4& lanternModel) const;
    void loseLife(const std::string& reason); // a fall, or the lighthouse going out
    float worldLight() const;                 // 0 = night .. 1 = relit, for the renderer
    void updateTitle(float frameDt);
    void saveScreenshot(const std::string& path) const;

    AppOptions m_options;

    // This part of the code is for the declaration order matters: the window (GL context) must outlive every GL object.
    Window m_window;
    std::unique_ptr<Renderer> m_renderer;
    std::unique_ptr<UiRenderer> m_ui;       // 2D text and panels for the menu screens
    std::unique_ptr<Model> m_playerModel;   // the scavenger, loaded with Assimp from assets/models
    std::unique_ptr<Model> m_scarfModel;    // one tail of its scarf (drawn twice, swinging)
    std::unique_ptr<Model> m_lanternModel;  // its lantern, which swings from the staff
    std::unique_ptr<Model> m_eyesModel;     // its eyes (separate so they can blink)
    Pendulum m_lantern;                     // how the lantern is swinging
    glm::vec3 m_prevVelocity{0.0f};         // to work out the player's acceleration
    // Lightkeeper update: light particles (orb, also used for glow halos), the lighthouse,
    // its lamp and its beam. (The crystal and portal models are no longer used.)
    std::unique_ptr<Model> m_orbModel;
    std::unique_ptr<Model> m_lighthouseModel;
    std::unique_ptr<Model> m_lampModel;
    std::unique_ptr<Model> m_beamModel;
    std::unique_ptr<Model> m_heartModel;    // (no longer drawn: spare lanterns use m_lanternModel)
    // Cosy pass: fluffy clouds for cloud platforms, lamp posts and bunting.
    std::unique_ptr<Model> m_cloudModel;
    std::unique_ptr<Model> m_lampPostModel;
    std::unique_ptr<Model> m_buntingPoleModel;
    std::unique_ptr<Model> m_buntingModel;
    std::vector<Decoration> m_decor;        // where they go on this level
    float m_puffTime = 0.0f;                // a cloud puff after a tumble: counts down from kPuffTime
    std::unique_ptr<IAudio> m_audio;        // irrKlang, or silent if built without it

    // Screens: title -> instructions -> game. Esc goes back one step.
    enum Screen { TitleScreen = 0, InstructionsScreen = 1, GameScreen = 2, StoryScreen = 3 };
    int m_screen = TitleScreen;
    double m_screenStart = 0.0; // when the current screen was entered (the story fades in)

    JumpPhysics m_physics;
    LevelGenerator m_generator;
    LevelDesc m_level;
    FlyCamera m_camera;      // debug free camera (F2)
    OrbitCamera m_orbit;     // third-person camera that follows the player
    bool m_freeCamera = false;
    bool m_wireframe = false;
    bool m_shadows = true;        // F3
    bool m_landingMarker = true;  // F4
    bool m_frustumCulling = true; // F5
    float m_squash = 0.0f;        // squash & stretch: + squashes (landing), - stretches (jumping)
    float m_lockedMessage = 0.0f; // seconds left of the "collect every crystal" message

    // Player and physics
    Player m_player;
    std::unique_ptr<Level> m_world;         // moves the platforms and keeps their collision boxes
    glm::vec3 m_prevPlayerCentre{0.0f};     // for smooth rendering between physics steps
    glm::vec3 m_checkpoint{0.0f};
    int m_checkpointIndex = 0;              // which platform the checkpoint is on
    bool m_jumpQueued = false;
    int m_falls = 0;

    // Level progress
    // Igniting: the light has been delivered and the lighthouse is coming to life (a few
    // seconds), before the level-complete screen.
    enum class State { Playing, Igniting, Won, GameOver };
    State m_state = State::Playing;
    RunState m_run;           // lives, score (levels cleared) and best score
    Lighthouse m_lighthouse;  // this level's lighthouse: fuel and ignition
    HighScoreTable m_highScores;
    std::string m_highScoreFile;
    bool m_enteringName = false; // typing initials on the game-over screen
    std::string m_nameEntry;
    int m_newRank = -1;          // where the last saved score went in the table

    // Messages on screen: the level banner (and any new platform type), and short
    // notices such as "+1 LIFE".
    std::string m_bannerTitle, m_bannerText;
    float m_bannerTime = 0.0f;
    std::string m_message;
    bool m_messageGood = true;
    float m_messageTime = 0.0f;
    float m_elapsed = 0.0f;  // level timer; stops when the level is won
    int m_frame = 0;

    float m_titleTimer = 0.0f;
    int m_titleFrames = 0;
};

} // This part of the code is for the namespace sr
