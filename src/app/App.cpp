#include "app/App.h"
#include "app/Hud.h"
#include "app/Menus.h"
#include "game/Story.h"

#include <GLFW/glfw3.h>
#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <vector>

namespace sr {

namespace {

constexpr float kMouseSensitivity = 0.0025f; // This part of the code is for the radians per pixel
constexpr float kFlySpeed = 12.0f;           // This part of the code is for the units per second (x4 with Shift)
constexpr double kFixedStep = 1.0 / 120.0;   // physics runs at a fixed 120 Hz, whatever the frame rate
const glm::vec3 kCameraTargetOffset(0.0f, 0.6f, 0.0f); // orbit around the player's chest, not their feet
constexpr float kCrystalPickupRadius = 1.1f;  // distance from the player's centre that collects a crystal
constexpr float kLighthouseReach = 2.0f;      // how close (sideways) to the lighthouse counts as reaching it
constexpr float kTowerRadius = 1.3f;          // the player is kept this far from the tower's centre
constexpr float kHeartPickupRadius = 1.2f;    // distance from the player's centre that collects a heart
constexpr float kIceTraction = 0.12f;         // how much grip the player has on ice (1 = normal)
constexpr float kPuffTime = 0.8f;             // how long the "a cloud caught you" puff lasts
constexpr float kBannerTime = 3.0f;           // how long "LEVEL N" stays on screen
constexpr float kNewTypeBannerTime = 6.0f;    // longer when it introduces a new platform type

glm::vec4 platformColour(const PlatformDesc& p, size_t index) {
    switch (p.type) {
    // Cosy pass: softer, warmer colours. They tint the wooden tops and the stone sides.
    case PlatformType::Start:  return {0.45f, 0.72f, 0.40f, 1.0f};    // meadow green
    case PlatformType::Moving: return {0.40f, 0.60f, 0.98f, 1.0f};    // painted blue
    case PlatformType::Bounce: return {1.00f, 0.58f, 0.28f, 1.0f};    // peach
    case PlatformType::Goal:   return {0.72f, 0.55f, 0.95f, 1.0f};    // lilac
    case PlatformType::Crumbling: return {0.95f, 0.80f, 0.60f, 1.0f}; // crate (wood is drawn in the shader)
    case PlatformType::Lift:   return {0.38f, 0.82f, 0.72f, 1.0f};    // mint
    case PlatformType::Cloud:  return {0.97f, 0.90f, 1.00f, 1.0f};    // (drawn as a fluffy cloud model)
    case PlatformType::Ice:    return {0.70f, 0.88f, 1.00f, 1.0f};
    case PlatformType::Normal: break;
    }
    // This part of the code is for the slight per-platform variation so the path doesn't look copy-pasted.
    const float v = 0.86f + 0.14f * std::sin(static_cast<float>(index) * 12.9898f);
    return {0.66f * v, 0.58f * v, 0.46f * v, 1.0f};
}

// What to tell the player when a level brings in a new platform type.
bool newTypeBanner(int level, std::string& title, std::string& text) {
    for (PlatformType t : {PlatformType::Crumbling, PlatformType::Lift, PlatformType::Cloud, PlatformType::Ice}) {
        if (unlockLevel(t) != level) {
            continue;
        }
        switch (t) {
        case PlatformType::Crumbling: title = "NEW: WOBBLY CRATES"; text = "THEY WOBBLE, THEN TUMBLE DOWN - HOP ALONG QUICKLY"; break;
        case PlatformType::Lift:      title = "NEW: LIFTS"; text = "UP AND DOWN THEY GO - TIME YOUR HOP"; break;
        case PlatformType::Cloud:     title = "NEW: FLUFFY CLOUDS"; text = "THEY DRIFT AWAY FOR A MOMENT, THEN PUFF BACK"; break;
        default:                      title = "NEW: FROSTY PLANKS"; text = "SLIPPERY UNDERFOOT - TAKE IT SLOWLY"; break;
        }
        return true;
    }
    return false;
}

} //This part of the code is for the namespace

std::string App::topScoreText() const {
    if (m_highScores.entries().empty()) {
        return "";
    }
    const HighScoreTable::Entry& top = m_highScores.entries().front();
    return top.initials + "  " + std::to_string(top.score);
}

App::App(const AppOptions& options, const std::string& resourceRoot)
    : m_options(options),
      m_window(WindowConfig{options.width, options.height, "Little Lantern", options.vsync, false, true, 4}),
      m_generator(m_physics),
      m_camera({0.0f, 9.0f, 16.0f}, 0.0f, -0.4f),
      m_player(m_physics) {
    m_renderer = std::make_unique<Renderer>(resourceRoot + "shaders/");
    m_playerModel = std::make_unique<Model>(resourceRoot + "assets/models/player.obj");
    m_scarfModel = std::make_unique<Model>(resourceRoot + "assets/models/scarf_tail.obj");
    m_lanternModel = std::make_unique<Model>(resourceRoot + "assets/models/lantern.obj");
    m_eyesModel = std::make_unique<Model>(resourceRoot + "assets/models/eyes.obj");
    m_cloudModel = std::make_unique<Model>(resourceRoot + "assets/models/cloud_puff.obj");
    m_lampPostModel = std::make_unique<Model>(resourceRoot + "assets/models/lamp_post.obj");
    m_buntingPoleModel = std::make_unique<Model>(resourceRoot + "assets/models/bunting_pole.obj");
    m_buntingModel = std::make_unique<Model>(resourceRoot + "assets/models/bunting.obj");
    m_orbModel = std::make_unique<Model>(resourceRoot + "assets/models/orb.obj");
    m_lighthouseModel = std::make_unique<Model>(resourceRoot + "assets/models/lighthouse.obj");
    m_lampModel = std::make_unique<Model>(resourceRoot + "assets/models/lighthouse_lamp.obj");
    m_beamModel = std::make_unique<Model>(resourceRoot + "assets/models/beam.obj");
    m_heartModel = std::make_unique<Model>(resourceRoot + "assets/models/heart.obj");
    m_audio = createAudio(resourceRoot + "assets/sounds/");
    m_audio->startAmbience();
    m_ui = std::make_unique<UiRenderer>(resourceRoot + "shaders/");
    // The high-score table is kept in a small text file, so it survives closing the game.
    m_highScoreFile = m_options.highScoreFile.empty() ? resourceRoot + "highscores.txt" : m_options.highScoreFile;
    if (!m_highScores.load(m_highScoreFile)) {
        std::fprintf(stderr, "Could not read high scores from %s\n", m_highScoreFile.c_str());
    }

    m_run.newRun(m_options.startLevel);
    generate(m_options.seed);

    // Start on the title screen, unless told otherwise (automated tests go straight to the game).
    const std::string& start = m_options.startScreen;
    if (start == "game" || (start.empty() && m_options.smokeTestFrames > 0)) {
        enterScreen(GameScreen);
    } else if (start == "gameover") { // for screenshots of the game-over screen: a run that cleared 4 levels
        enterScreen(GameScreen);
        for (int i = 0; i < 4; ++i) {
            m_run.levelCleared();
        }
        while (!m_run.loseLife()) {
        }
        gameOver();
    } else if (start == "instructions") {
        enterScreen(InstructionsScreen);
    } else if (start == "story") {
        enterScreen(StoryScreen);
    } else {
        enterScreen(TitleScreen);
    }

    std::printf(
        "\nControls\n"
        "  WASD / arrows    move             Space  jump (hold for higher)\n"
        "  Mouse / Q E      orbit camera     Scroll zoom           Tab  free / capture the mouse\n"
        "  R                restart level    N / B  next / previous seed (Enter after winning)\n"
        "  Goal: gather every light particle, then carry the light to the lighthouse\n"
        "  If the lighthouse burns out before you get there, the dark takes a life\n"
        "  You have 3 lives; your score is the number of levels you clear\n"
        "  F2               free-fly camera (WASD fly, E / Q up / down, Shift faster)\n"
        "  F1               wireframe        F3     shadows on/off  F4  landing marker on/off\n"
        "  F5               frustum culling on/off            M      mute\n"
        "  F12              screenshot       Esc    back to the title screen\n\n");
}

void App::enterScreen(int screen) {
    m_screen = screen;
    m_screenStart = glfwGetTime();
    // The mouse is free on menus and captured for playing (never captured in automated tests).
    m_window.setMouseCaptured(screen == GameScreen && m_options.smokeTestFrames == 0);
    if (screen == GameScreen) {
        faceForward(); // the camera circled behind the menus; start the level looking the right way
    }
}

void App::handleMenuInput() {
    const Input& in = m_window.input();
    const bool next = in.wasPressed(GLFW_KEY_ENTER) || in.wasPressed(GLFW_KEY_KP_ENTER) ||
                      in.wasPressed(GLFW_KEY_SPACE) || in.gamepad().startPressed || in.gamepad().jumpPressed;
    const bool back = in.wasPressed(GLFW_KEY_ESCAPE) || in.wasPressed(GLFW_KEY_BACKSPACE);

    // Title -> story -> instructions -> game; Esc goes back a screen (and quits from the title).
    if (m_screen == TitleScreen) {
        if (next) enterScreen(StoryScreen);
        else if (back) m_window.requestClose(); // Esc on the title screen quits
    } else if (m_screen == StoryScreen) {
        if (next) enterScreen(InstructionsScreen);
        else if (back) enterScreen(TitleScreen);
    } else if (m_screen == InstructionsScreen) {
        if (next) enterScreen(GameScreen);
        else if (back) enterScreen(StoryScreen);
    }
}

void App::generate(uint32_t seed) {
    m_options.seed = seed;
    m_level = m_generator.generate(seed, m_run.levelNumber());
    m_decor = placeDecorations(m_level);
    std::printf("Level %d (seed %u): %zu platforms, %zu crystal spots%s\n", m_level.levelNumber, seed,
                m_level.platforms.size(), m_level.crystals.size(), m_level.hasBranch() ? ", bonus path" : "");

    // The sea of clouds below is generated from the same seed, centred under the path,
    // and sits below the height where a fall costs a life.
    glm::vec3 centre(0.0f);
    for (const PlatformDesc& p : m_level.platforms) {
        centre += p.centre;
    }
    m_renderer->setCloudSea(seed, centre / static_cast<float>(m_level.platforms.size()), m_level.killHeight - 10.0f);

    // The Level moves the moving platforms and gives the player their collision boxes.
    m_world = std::make_unique<Level>(m_level);

    m_checkpoint = m_level.spawn;
    m_checkpointIndex = 0;
    m_falls = 0;
    m_elapsed = 0.0f;
    m_state = State::Playing;
    m_squash = 0.0f;
    m_lockedMessage = 0.0f;
    m_messageTime = 0.0f;

    // The lighthouse starts with enough fuel for a level of this length.
    m_lighthouse.reset(Lighthouse::fuelFor(m_level.pathCount));

    m_bannerTitle = "LIGHTHOUSE " + std::to_string(m_level.levelNumber);
    m_bannerText.clear();
    m_bannerTime = kBannerTime;
    std::string title, text;
    if (newTypeBanner(m_level.levelNumber, title, text)) {
        m_bannerTitle += "  -  " + title;
        m_bannerText = text;
        m_bannerTime = kNewTypeBannerTime;
    }
    respawn(); // also turns the player and camera to face the way forward
}

void App::startRun(uint32_t seed) {
    m_run.newRun();
    generate(seed);
}

void App::respawn() {
    m_player.reset(m_checkpoint);
    m_lantern.reset();
    m_prevVelocity = glm::vec3(0.0f);
    m_prevPlayerCentre = m_player.centre();
    faceForward();
}

void App::faceForward() {
    // Playtest round 1: after a restart the camera kept its old direction, so testers
    // started facing sideways or backwards. Now the player and the camera both turn
    // towards the next platform: further along the path, or back to the main path
    // from the end of a bonus side path.
    const PlatformDesc& here = m_level.platforms[static_cast<size_t>(m_checkpointIndex)];
    int next = m_checkpointIndex + 1;
    if (here.branchFrom >= 0) {
        next = here.branchFrom;
    } else if (m_checkpointIndex >= m_level.goalIndex()) {
        next = m_level.goalIndex();
    }
    glm::vec3 dir = m_level.platforms[static_cast<size_t>(next)].centre - here.centre;
    dir.y = 0.0f;
    if (glm::length(dir) < 1e-3f) {
        dir = glm::vec3(0.0f, 0.0f, -1.0f);
    }
    m_orbit.setYaw(OrbitCamera::yawLookingAlong(dir));
    m_player.setFacingYaw(std::atan2(dir.x, dir.z));
    m_orbit.snapTo(m_player.centre() + kCameraTargetOffset);
}

void App::gameOver() {
    m_state = State::GameOver;
    m_newRank = -1;
    m_nameEntry.clear();
    // A score good enough for the table: ask for initials before showing it.
    m_enteringName = m_highScores.qualifies(m_run.score());
}

void App::handleNameEntry(const Input& in) {
    // Letters and digits add to the initials (up to 3), Backspace removes the last one,
    // Enter saves once all 3 are typed. Uses GLFW key codes, which match capital letters.
    for (int key = GLFW_KEY_A; key <= GLFW_KEY_Z; ++key) {
        if (in.wasPressed(key) && static_cast<int>(m_nameEntry.size()) < HighScoreTable::kInitialsLength) {
            m_nameEntry += static_cast<char>('A' + (key - GLFW_KEY_A));
        }
    }
    for (int d = 0; d <= 9; ++d) {
        if ((in.wasPressed(GLFW_KEY_0 + d) || in.wasPressed(GLFW_KEY_KP_0 + d)) &&
            static_cast<int>(m_nameEntry.size()) < HighScoreTable::kInitialsLength) {
            m_nameEntry += static_cast<char>('0' + d);
        }
    }
    if (in.wasPressed(GLFW_KEY_BACKSPACE) && !m_nameEntry.empty()) {
        m_nameEntry.pop_back();
    }
    const bool enter = in.wasPressed(GLFW_KEY_ENTER) || in.wasPressed(GLFW_KEY_KP_ENTER);
    if (enter && static_cast<int>(m_nameEntry.size()) == HighScoreTable::kInitialsLength) {
        m_newRank = m_highScores.insert(m_nameEntry, m_run.score());
        m_enteringName = false;
        if (!m_highScores.save(m_highScoreFile)) {
            std::fprintf(stderr, "Could not save high scores to %s\n", m_highScoreFile.c_str());
        }
        m_audio->play(Sound::PortalOpen);
    }
}

void App::loseLife(const std::string& reason) {
    if (m_run.loseLife()) {
        gameOver();
        m_audio->play(Sound::GameOver);
        std::printf("Game over - lighthouses relit: %d (best %d)\n", m_run.score(), m_run.best());
        return;
    }
    m_audio->play(Sound::Fall);
    const std::string left = m_run.lives() == 1 ? "LAST LANTERN!" : std::to_string(m_run.lives()) + " LANTERNS LEFT";
    showMessage(reason.empty() ? "WHOOPS! " + left : reason + " - " + left, false);
    respawn();
    // Cosy pass: a kind landing. A puff of cloud catches the player at the checkpoint and
    // they pop back into shape.
    m_puffTime = kPuffTime;
    m_squash = 0.4f;
}

float App::worldLight() const {
    // Night while playing; brightening as the lighthouse ignites; relit once it's done.
    if (m_screen != GameScreen) {
        return 0.0f;
    }
    if (m_state == State::Won) {
        return 1.0f;
    }
    if (m_state == State::Igniting) {
        const float t = m_lighthouse.ignition();
        return t * t * (3.0f - 2.0f * t); // smoothstep: eases in and out
    }
    return 0.0f;
}

void App::showMessage(const std::string& text, bool good) {
    m_message = text;
    m_messageGood = good;
    m_messageTime = 1.8f;
}

void App::handleInput(float dt) {
    const Input& in = m_window.input();

    if (m_screen != GameScreen) {
        handleMenuInput();
        return; // menus use the keys; nothing in the game reacts this frame
    }
    if (in.wasPressed(GLFW_KEY_ESCAPE)) {
        enterScreen(TitleScreen); // the level keeps its progress, like a pause
        return;
    }
    if (in.wasPressed(GLFW_KEY_TAB)) m_window.setMouseCaptured(!m_window.mouseCaptured());
    if (m_state == State::GameOver && m_enteringName) {
        handleNameEntry(in); // every key goes to the initials (so M doesn't mute, R doesn't restart...)
        return;
    }
    if (m_state == State::GameOver) {
        // Enter (or R) starts a new run on a fresh level.
        if (in.wasPressed(GLFW_KEY_ENTER) || in.wasPressed(GLFW_KEY_KP_ENTER) || in.wasPressed(GLFW_KEY_R) ||
            in.gamepad().startPressed) {
            startRun(m_options.seed + 1);
        }
        return;
    }
    // The score was already added when the level was won; Enter moves on to the next level.
    // N and B change the seed without changing the level number (for practice and testing).
    if (in.wasPressed(GLFW_KEY_N) || (m_state == State::Won && in.wasPressed(GLFW_KEY_ENTER))) {
        generate(m_options.seed + 1);
    }
    if (in.wasPressed(GLFW_KEY_B) && m_options.seed > 1) generate(m_options.seed - 1);
    if (in.wasPressed(GLFW_KEY_F1)) m_wireframe = !m_wireframe;
    if (in.wasPressed(GLFW_KEY_F2)) m_freeCamera = !m_freeCamera;
    if (in.wasPressed(GLFW_KEY_F3)) m_shadows = !m_shadows;
    if (in.wasPressed(GLFW_KEY_F4)) m_landingMarker = !m_landingMarker;
    if (in.wasPressed(GLFW_KEY_F5)) m_frustumCulling = !m_frustumCulling;
    if (in.wasPressed(GLFW_KEY_M)) m_audio->setMuted(!m_audio->isMuted());
    if (in.wasPressed(GLFW_KEY_R)) {
        // Restart the whole level: same seed, so the same platforms, but crystals,
        // timer and falls all reset (generate() rebuilds everything from the seed).
        // Lives are kept as they are, so restarting can't be used to win lives back.
        generate(m_options.seed);
        return;
    }

    if (!m_freeCamera) {
        // Queue jump presses so a press between two physics steps is never lost.
        if (in.wasPressed(GLFW_KEY_SPACE) || in.gamepad().jumpPressed) {
            m_jumpQueued = true;
        }
        return; // the player moves in fixedUpdate, the orbit camera in updateCamera
    }

    if (m_options.smokeTestFrames > 0) {
        // This part of the code is for the scripted camera for automated runs: drift forward while turning slowly.
        m_camera.rotate(0.15f * dt, 0.0f);
        m_camera.move({0.0f, 0.0f, 1.0f}, 4.0f * dt);
        return;
    }

    if (m_window.mouseCaptured()) {
        const glm::vec2 md = in.mouseDelta();
        m_camera.rotate(-md.x * kMouseSensitivity, -md.y * kMouseSensitivity);
    }

    glm::vec3 dir(0.0f);
    if (in.isDown(GLFW_KEY_W)) dir.z += 1.0f;
    if (in.isDown(GLFW_KEY_S)) dir.z -= 1.0f;
    if (in.isDown(GLFW_KEY_D)) dir.x += 1.0f;
    if (in.isDown(GLFW_KEY_A)) dir.x -= 1.0f;
    if (in.isDown(GLFW_KEY_E)) dir.y += 1.0f;
    if (in.isDown(GLFW_KEY_Q)) dir.y -= 1.0f;
    if (glm::length(dir) > 0.0f) {
        const float speed = kFlySpeed * (in.isDown(GLFW_KEY_LEFT_SHIFT) ? 4.0f : 1.0f);
        m_camera.move(glm::normalize(dir), speed * dt);
    }
}

void App::updateCamera(float dt) {
    const Input& in = m_window.input();
    if (m_screen != GameScreen) {
        // Behind the menus, the camera slowly circles the player as a backdrop.
        m_orbit.addInput(0.12f * dt, 0.0f, 0.0f);
        m_orbit.follow(m_player.centre() + kCameraTargetOffset, dt);
        return;
    }
    if (!m_freeCamera) {
        if (m_window.mouseCaptured()) {
            const glm::vec2 md = in.mouseDelta();
            m_orbit.addInput(-md.x * kMouseSensitivity, md.y * kMouseSensitivity, 0.0f);
        }
        float keyYaw = 0.0f;
        if (in.isDown(GLFW_KEY_Q)) keyYaw += 2.2f * dt;
        if (in.isDown(GLFW_KEY_E)) keyYaw -= 2.2f * dt;
        const glm::vec2 rs = in.gamepad().rightStick;
        m_orbit.addInput(keyYaw - rs.x * 2.8f * dt, rs.y * 1.8f * dt, -in.scrollDelta());
        if (m_options.smokeTestFrames > 0) {
            m_orbit.addInput(0.15f * dt, 0.0f, 0.0f); // slow orbit so screenshots show depth
        }
    }
    m_orbit.follow(m_player.centre() + kCameraTargetOffset, dt);
}

PlayerInput App::gatherPlayerInput() {
    const Input& in = m_window.input();
    PlayerInput p;
    p.cameraYaw = m_orbit.yaw(); // movement is relative to where the camera looks
    if (m_freeCamera) {
        return p; // WASD flies the debug camera instead
    }
    if (m_options.smokeTestFrames > 0) {
        // Scripted run for automated testing: run forward and hop periodically.
        p.move = {0.0f, 1.0f};
        p.jumpHeld = (m_frame % 50) < 25;
        p.jumpPressed = (m_frame % 50) == 0;
        return p;
    }
    if (in.isDown(GLFW_KEY_W) || in.isDown(GLFW_KEY_UP)) p.move.y += 1.0f;
    if (in.isDown(GLFW_KEY_S) || in.isDown(GLFW_KEY_DOWN)) p.move.y -= 1.0f;
    if (in.isDown(GLFW_KEY_D) || in.isDown(GLFW_KEY_RIGHT)) p.move.x += 1.0f;
    if (in.isDown(GLFW_KEY_A) || in.isDown(GLFW_KEY_LEFT)) p.move.x -= 1.0f;
    if (in.gamepad().connected) {
        p.move += glm::vec2(in.gamepad().leftStick.x, -in.gamepad().leftStick.y);
    }
    p.jumpHeld = in.isDown(GLFW_KEY_SPACE) || in.gamepad().jumpDown;
    p.jumpPressed = m_jumpQueued;
    return p;
}

void App::fixedUpdate(float dt) {
    m_world->update(dt); // move platforms first, so the player can ride them this step
    m_prevPlayerCentre = m_player.centre();
    m_bannerTime = std::max(0.0f, m_bannerTime - dt);
    m_messageTime = std::max(0.0f, m_messageTime - dt);
    m_puffTime = std::max(0.0f, m_puffTime - dt);

    // The lighthouse burns down while you play. If it goes out, the dark takes a life.
    // After the light is delivered it ignites over a few seconds, then the level is complete.
    if (m_screen == GameScreen && (m_state == State::Playing || m_state == State::Igniting)) {
        if (m_lighthouse.update(dt) && m_state == State::Playing) {
            loseLife("YOUR LANTERN FLICKERED OUT");
        }
        if (m_state == State::Igniting && m_lighthouse.fullyLit()) {
            m_state = State::Won;
            m_run.levelCleared(); // +1 score; the next level will be one harder
            m_audio->play(Sound::Win);
            std::printf("Lighthouse %d relit in %.1f s with %d falls. Score %d. Press Enter for the next one.\n",
                        m_level.levelNumber, m_elapsed, m_falls, m_run.score());
        }
    }
    if (m_state != State::Playing || m_screen != GameScreen) {
        return; // platforms keep moving; the player waits (level won, game over, or a menu is open)
    }
    m_elapsed += dt;
    PlayerInput input = gatherPlayerInput();
    m_jumpQueued = false;
    // Ice is slippery: less grip while standing on it.
    const int ground = m_player.isGrounded() ? m_player.groundIndex() : -1;
    if (ground >= 0 && m_level.platforms[static_cast<size_t>(ground)].type == PlatformType::Ice) {
        input.traction = kIceTraction;
    }
    const PlayerEvents events = m_player.update(dt, input, m_world->colliders(), m_world->colliderDeltas());

    // The lantern swings from the player's acceleration, measured in the player's own
    // frame (forwards = the way it's facing).
    {
        const glm::vec3 accel = (m_player.velocity() - m_prevVelocity) / dt;
        m_prevVelocity = m_player.velocity();
        const float yaw = m_player.facingYaw();
        const glm::vec3 forward(std::sin(yaw), 0.0f, std::cos(yaw));
        const glm::vec3 right(std::cos(yaw), 0.0f, -std::sin(yaw));
        m_lantern.update(dt, glm::vec2(glm::dot(accel, right), glm::dot(accel, forward)));
    }

    // Crumbling platforms start to give way once stood on.
    if (m_player.isGrounded() && m_world->standOn(m_player.groundIndex())) {
        m_audio->play(Sound::Crumble);
    }

    if (events.jumped) {
        m_audio->play(Sound::Jump);
        m_squash = -0.22f; // stretch upwards on take-off
    }

    // Bounce pads: landing on one launches the player much higher than a jump.
    // The generator already plans the next platform for this bigger arc.
    if (events.landed && m_player.groundIndex() >= 0 &&
        m_level.platforms[m_player.groundIndex()].type == PlatformType::Bounce) {
        m_player.launch(m_physics.bounceSpeed);
        m_audio->play(Sound::Bounce);
        m_squash = 0.35f;
    } else if (events.landed) {
        if (events.landingSpeed > 6.0f) {
            m_audio->play(Sound::Land);
        }
        m_squash = std::clamp(events.landingSpeed * 0.02f, 0.0f, 0.3f); // harder landings squash more
    }
    m_squash *= std::exp(-9.0f * dt); // spring back to normal shape

    // Checkpoint: the last start or normal platform the player stood on.
    if (m_player.isGrounded() && m_player.groundIndex() >= 0) {
        const PlatformDesc& p = m_level.platforms[m_player.groundIndex()];
        if (p.type == PlatformType::Start || p.type == PlatformType::Normal) {
            m_checkpoint = glm::vec3(p.centre.x, p.top(), p.centre.z);
            m_checkpointIndex = m_player.groundIndex();
        }
    }

    // Extra-life hearts, at the end of bonus side paths.
    if (m_world->collectHeartsNear(m_player.centre(), kHeartPickupRadius) > 0) {
        m_audio->play(Sound::ExtraLife);
        showMessage(m_run.gainLife() ? "+1 LANTERN" : "LANTERNS FULL", true);
    }

    // Light particles (the level's "crystals"): collected by touching them. Each one also
    // feeds the lighthouse a little.
    const int before = m_world->collectedCount();
    if (const int got = m_world->collectNear(m_player.centre(), kCrystalPickupRadius); got > 0) {
        m_audio->play(Sound::Collect);
        m_lighthouse.addFuel(Lighthouse::kFuelPerParticle * static_cast<float>(got));
        std::printf("Light %d / %d\n", m_world->collectedCount(), m_world->totalCrystals());
        if (m_world->portalOpen() && before < m_world->totalCrystals()) {
            m_audio->play(Sound::PortalOpen);
            std::printf("All the light gathered - take it to the lighthouse!\n");
        }
    }

    // The lighthouse: reaching it with all the light ignites it. Without all the light,
    // the tower stays solid and the player is told why.
    m_lockedMessage = std::max(0.0f, m_lockedMessage - dt);
    const glm::vec3 base = m_world->portalPosition();
    glm::vec3 away = m_player.centre() - base;
    const bool sameHeight = std::abs(away.y) < 2.5f;
    away.y = 0.0f;
    const float sideways = glm::length(away);
    if (sameHeight && sideways < kLighthouseReach) {
        if (m_world->portalOpen()) {
            m_state = State::Igniting;
            m_lighthouse.ignite();
            m_audio->play(Sound::PortalOpen);
            std::printf("The lighthouse is igniting!\n");
        } else if (m_lockedMessage <= 0.0f) {
            m_lockedMessage = 2.5f; // tell the player why nothing happened
        }
    }
    if (sameHeight && sideways < kTowerRadius && m_state == State::Playing) {
        // Keep the player outside the tower.
        const glm::vec3 dir = sideways > 1e-4f ? away / sideways : glm::vec3(0.0f, 0.0f, 1.0f);
        m_player.nudge(dir * (kTowerRadius - sideways));
    }

    // Fell off the level: lose a life, then back to the checkpoint, or game over.
    if (m_player.centre().y < m_level.killHeight) {
        ++m_falls;
        loseLife("");
    }
}

RenderScene App::buildScene(float time, float alpha) const {
    RenderScene s;
    const float aspect = m_window.aspect();
    s.view = m_freeCamera ? m_camera.view() : m_orbit.view();
    s.projection = m_freeCamera ? m_camera.projection(aspect) : m_orbit.projection(aspect);
    s.cameraPos = m_freeCamera ? m_camera.position() : m_orbit.position();
    s.time = time;

    s.platforms.reserve(m_level.platforms.size());
    for (size_t i = 0; i < m_level.platforms.size(); ++i) {
        const PlatformDesc& p = m_level.platforms[i];
        const float size = m_world->platformScale(i); // clouds and returning platforms grow and shrink
        if (size < 0.02f) {
            continue; // gone for now
        }
        // This part of the code is for the cube mesh spans -1..1, so scaling by the half-extents gives the platform's size.
        // Moving platforms are drawn blended between physics steps, like the player.
        const glm::mat4 model = glm::scale(glm::translate(glm::mat4(1.0f), m_world->platformCentre(i, alpha)), p.halfExtents * size);
        // Warning flash: a crumbling platform about to fall, or a cloud about to vanish.
        const float warning = m_world->platformWarning(i);
        if (p.type == PlatformType::Cloud) {
            // Cosy pass: cloud platforms are drawn as a fluffy cloud model filling the same box.
            ModelInstance cloud{m_cloudModel.get(), model};
            cloud.extraEmissive = glm::vec3(0.6f, 0.15f, 0.1f) * warning;
            s.models.push_back(cloud);
            continue;
        }
        PlatformDraw d{model, platformColour(p, i)};
        d.color = glm::mix(d.color, glm::vec4(1.0f, 0.35f, 0.25f, 1.0f), 0.55f * warning);
        d.textureOrigin = p.centre; // keeps the texture still on the platform as it moves
        d.surface = p.type == PlatformType::Ice ? 2.0f : p.type == PlatformType::Crumbling ? 3.0f : 0.0f;
        s.platforms.push_back(d);
    }

    // Player: the scavenger, turned to face where it's going. Its position is blended
    // between the last two physics steps so movement looks smooth at any frame rate.
    const glm::vec3 centre = glm::mix(m_prevPlayerCentre, m_player.centre(), alpha);
    const glm::vec3 feet = centre - glm::vec3(0.0f, m_player.halfExtents().y, 0.0f); // the model's origin is at its feet
    const glm::vec3 v = m_player.velocity();
    const float run = std::min(glm::length(glm::vec2(v.x, v.z)) / m_physics.runSpeed, 1.0f);
    const float fall = std::clamp(-v.y / m_physics.maxFallSpeed, 0.0f, 1.0f);
    const float t = static_cast<float>(glfwGetTime());
    // A small bob with each stride while running on the ground.
    const float bob = m_player.isGrounded() ? 0.035f * std::abs(std::sin(t * 13.0f)) * run : 0.0f;
    glm::mat4 body = glm::translate(glm::mat4(1.0f), feet + glm::vec3(0.0f, bob, 0.0f));
    body = glm::rotate(body, m_player.facingYaw(), glm::vec3(0.0f, 1.0f, 0.0f));
    body = glm::rotate(body, 0.14f * run, glm::vec3(1.0f, 0.0f, 0.0f)); // leans into a run
    // Squash & stretch: shorter and wider on landing, taller and thinner on take-off.
    body = glm::scale(body, glm::vec3(1.0f + m_squash * 0.5f, 1.0f - m_squash, 1.0f + m_squash * 0.5f));
    s.models.push_back({m_playerModel.get(), body});

    // The eyes blink every few seconds: squashed flat for a moment around their centre.
    const float blinkPhase = std::fmod(t, 3.7f);
    const float blink = blinkPhase < 0.15f ? 1.0f - 0.9f * std::sin(3.14159f * blinkPhase / 0.15f) : 1.0f;
    const glm::vec3 eyesCentre(0.0f, 1.175f, 0.27f); // in the model's own space (see gen_assets.py)
    glm::mat4 eyes = glm::translate(body, eyesCentre);
    eyes = glm::scale(eyes, glm::vec3(1.0f, blink, 1.0f));
    eyes = glm::translate(eyes, -eyesCentre);
    s.models.push_back({m_eyesModel.get(), eyes});

    // The lantern hangs from the staff's hook and swings (see Pendulum).
    const glm::vec2 swing = m_lantern.angle();
    glm::mat4 lantern = glm::translate(body, glm::vec3(0.33f, 1.44f, 0.335f)); // the hook, in the model's space
    lantern = glm::rotate(lantern, swing.y, glm::vec3(1.0f, 0.0f, 0.0f));       // backwards / forwards
    lantern = glm::rotate(lantern, swing.x, glm::vec3(0.0f, 0.0f, 1.0f));       // side to side
    s.models.push_back({m_lanternModel.get(), lantern});

    // The scarf's two tails hang from the back of the neck. They swing back the faster
    // the player runs, float up while falling, and flutter a little all the time.
    for (int k = 0; k < 2; ++k) {
        const float side = k == 0 ? -0.07f : 0.07f;
        const float swing = 0.15f + 1.05f * run + 0.9f * fall +
                            (0.06f + 0.12f * run) * std::sin(t * (7.0f + 2.0f * static_cast<float>(k)) + static_cast<float>(k));
        glm::mat4 tail = glm::translate(body, glm::vec3(side, 1.0f, -0.2f));
        tail = glm::rotate(tail, std::min(swing, 1.5f), glm::vec3(1.0f, 0.0f, 0.0f)); // swings back (towards -Z)
        tail = glm::rotate(tail, side * 1.5f, glm::vec3(0.0f, 0.0f, 1.0f));           // the two tails splay apart
        s.models.push_back({m_scarfModel.get(), tail});
    }
    s.shadowFocus = centre; // the shadow map follows the player
    s.playerFeet = feet;    // for the landing marker

    s.worldLight = worldLight();
    addPickupsAndLighthouse(s, lantern);
    return s;
}

void App::addPickupsAndLighthouse(RenderScene& s, const glm::mat4& lanternModel) const {
    const float t = m_world->time();
    const glm::vec3 playerCentre = m_player.centre();
    const glm::vec3 warm(1.0f, 0.78f, 0.45f); // the colour of the light in this world
    const auto halo = [&](const glm::vec3& pos, float size, const glm::vec3& color) {
        GlowInstance g;
        g.model = m_orbModel.get();
        g.transform = glm::scale(glm::translate(glm::mat4(1.0f), pos), glm::vec3(size));
        g.color = color;
        s.glows.push_back(g);
    };
    // The shader has room for 8 point lights. In the dark they matter most, so they are
    // chosen in order of importance: the player's light, the lighthouse, hearts, then
    // the nearest light particles.
    std::vector<PointLight> lights;

    // The light the scavenger carries: an orb inside the lantern on its staff that grows
    // brighter and lights a wider circle with every particle gathered.
    const float carried = m_world->totalCrystals() > 0
                              ? static_cast<float>(m_world->collectedCount()) / static_cast<float>(m_world->totalCrystals())
                              : 0.0f;
    if (m_screen == GameScreen && m_state == State::Playing) { // gone once delivered to the lighthouse
        // The middle of the lantern's glass, in the lantern model's own space (see gen_assets.py).
        const glm::vec3 lantern = glm::vec3(lanternModel * glm::vec4(0.0f, -0.21f, 0.0f, 1.0f));
        const float orb = (0.22f + 0.22f * carried) * (0.92f + 0.08f * std::sin(t * 11.0f)); // flickers like a flame
        ModelInstance core{m_orbModel.get(), glm::scale(glm::translate(glm::mat4(1.0f), lantern), glm::vec3(orb))};
        core.glowScale = 0.35f + 0.25f * carried;
        s.models.push_back(core);
        halo(lantern, 0.6f + 1.0f * carried, warm * (0.12f + 0.28f * carried));
        lights.push_back({lantern, warm * (0.7f + 1.0f * carried), 5.0f + 7.0f * carried});
    }

    // The lighthouse on the goal platform. Its lamp is a weak, flickering ember that fades
    // as the fuel burns down; when the light is delivered it ignites, two beams sweep
    // round, and its light reaches across the level.
    const glm::vec3 base = m_world->portalPosition() - glm::vec3(0.0f, 1.6f, 0.0f); // goal platform top
    glm::mat4 tower = glm::translate(glm::mat4(1.0f), base);
    tower = glm::rotate(tower, m_world->portalYaw(), glm::vec3(0.0f, 1.0f, 0.0f)); // door faces the path
    s.models.push_back({m_lighthouseModel.get(), tower});

    const glm::vec3 lampPos = base + glm::vec3(0.0f, 4.95f, 0.0f);
    const float lit = m_lighthouse.ignited() ? m_lighthouse.ignition() : 0.0f;
    const bool ready = m_world->portalOpen() && !m_lighthouse.ignited();
    const float flicker = 0.85f + 0.15f * std::sin(t * 9.0f) * std::sin(t * 5.3f);
    const float ember = (0.12f + 0.45f * m_lighthouse.fraction()) * flicker;
    ModelInstance lamp{m_lampModel.get(), glm::translate(glm::mat4(1.0f), lampPos)};
    lamp.glowScale = lit > 0.0f ? 0.3f + 0.9f * lit : ember;
    if (ready) {
        lamp.extraEmissive = warm * (0.25f + 0.25f * std::sin(t * 4.0f)); // pulses: "bring the light here"
    }
    s.models.push_back(lamp);
    halo(lampPos, 1.6f + 3.0f * lit, warm * (lit > 0.0f ? 0.3f + 0.6f * lit : 0.4f * ember));
    lights.push_back({lampPos, lit > 0.0f ? warm * (1.2f + 3.0f * lit) : glm::vec3(0.9f, 0.35f, 0.12f) * ember * 2.0f,
                      6.0f + 34.0f * lit});
    if (lit > 0.0f) {
        const float beamLength = 40.0f;
        for (int k = 0; k < 2; ++k) {
            glm::mat4 m = glm::translate(glm::mat4(1.0f), lampPos);
            m = glm::rotate(m, t * 0.9f + 3.14159f * static_cast<float>(k), glm::vec3(0.0f, 1.0f, 0.0f));
            m = glm::rotate(m, -0.06f, glm::vec3(0.0f, 0.0f, 1.0f)); // tilted slightly down
            m = glm::scale(m, glm::vec3(beamLength, 3.5f, 3.5f));
            GlowInstance beam;
            beam.model = m_beamModel.get();
            beam.transform = m;
            beam.color = warm * 0.6f * lit;
            beam.beam = true;
            beam.origin = lampPos;
            beam.length = beamLength;
            s.glows.push_back(beam);
        }
    }

    // Cosy decorations (see game/Decor): lamp posts with a soft glow, and bunting strung
    // between two poles. The bunting is made of short garland pieces, so long edges get
    // more flags instead of stretched ones.
    for (const Decoration& d : m_decor) {
        if (d.kind == Decoration::Kind::LampPost) {
            s.models.push_back({m_lampPostModel.get(), glm::translate(glm::mat4(1.0f), d.a)});
            halo(d.a + glm::vec3(0.0f, 1.485f, 0.0f), 0.55f, warm * 0.35f);
            continue;
        }
        s.models.push_back({m_buntingPoleModel.get(), glm::translate(glm::mat4(1.0f), d.a)});
        s.models.push_back({m_buntingPoleModel.get(), glm::translate(glm::mat4(1.0f), d.b)});
        const glm::vec3 span = d.b - d.a;
        const float length = glm::length(span);
        if (length < 0.1f) {
            continue;
        }
        const int pieces = std::max(1, static_cast<int>(std::round(length)));
        const float piece = length / static_cast<float>(pieces);
        const glm::vec3 dir = span / length;
        const float angle = std::atan2(-dir.z, dir.x); // turns the garland's +X along the edge
        for (int k = 0; k < pieces; ++k) {
            glm::mat4 m = glm::translate(glm::mat4(1.0f), d.a + dir * (piece * static_cast<float>(k)) + glm::vec3(0.0f, 1.25f, 0.0f));
            m = glm::rotate(m, angle, glm::vec3(0.0f, 1.0f, 0.0f));
            m = glm::scale(m, glm::vec3(piece, 1.0f, 1.0f));
            s.models.push_back({m_buntingModel.get(), m});
        }
    }

    // The "a cloud caught you" puff: little clouds that billow out round the player's feet,
    // rise and shrink away.
    if (m_puffTime > 0.0f) {
        const float age = 1.0f - m_puffTime / kPuffTime; // 0 -> 1
        const glm::vec3 feet = playerCentre - glm::vec3(0.0f, m_player.halfExtents().y, 0.0f);
        for (int k = 0; k < 6; ++k) {
            const float a = 6.2831853f * static_cast<float>(k) / 6.0f + 0.4f;
            const float r = 0.35f + 0.6f * age;
            const glm::vec3 pos = feet + glm::vec3(r * std::cos(a), 0.15f + 0.4f * age, r * std::sin(a));
            const float size = 0.32f * (1.0f - age) * (1.0f + 0.3f * std::sin(a * 3.0f));
            s.models.push_back({m_cloudModel.get(), glm::scale(glm::translate(glm::mat4(1.0f), pos), glm::vec3(size))});
        }
        halo(feet + glm::vec3(0.0f, 0.4f, 0.0f), 1.6f, glm::vec3(0.5f) * (1.0f - age));
    }

    // Spare lanterns (extra lives): a little lantern bobbing above the end of a side path,
    // turning slowly, with a warm glow. (The rules still call them "hearts".)
    const auto& hearts = m_world->hearts();
    for (size_t i = 0; i < hearts.size(); ++i) {
        const Level::Crystal& h = hearts[i];
        float scale = 1.0f;
        if (h.collected) {
            const float age = t - h.collectedAt;
            if (age > 0.3f) continue;
            scale = (1.0f + age * 4.0f) * (1.0f - age / 0.3f);
        }
        const glm::vec3 pos = h.position + glm::vec3(0.0f, 0.2f * std::sin(t * 2.5f), 0.0f);
        // The lantern model hangs down from its origin, with its glass 0.21 below; at 2.5x
        // size, lift it so the glass is at `pos`.
        const float size = 2.5f * scale;
        glm::mat4 m = glm::translate(glm::mat4(1.0f), pos + glm::vec3(0.0f, 0.21f * size, 0.0f));
        m = glm::rotate(m, t * 1.2f, glm::vec3(0.0f, 1.0f, 0.0f));
        m = glm::scale(m, glm::vec3(size));
        s.models.push_back({m_lanternModel.get(), m});
        ModelInstance flame{m_orbModel.get(), glm::scale(glm::translate(glm::mat4(1.0f), pos), glm::vec3(0.9f * scale))};
        flame.glowScale = 0.7f;
        s.models.push_back(flame);
        if (!h.collected) {
            halo(pos, 1.8f, warm * 0.45f);
            lights.push_back({pos, warm * 1.6f, 5.0f});
        }
    }

    // Light particles: small glowing orbs that drift up and down, each with a halo and a
    // little light of its own. A collected one swells and fades away over 0.3 s.
    std::vector<std::pair<float, PointLight>> particleLights;
    const auto& particles = m_world->crystals();
    for (size_t i = 0; i < particles.size(); ++i) {
        const Level::Crystal& c = particles[i];
        float scale = 1.0f;
        if (c.collected) {
            const float age = t - c.collectedAt;
            if (age > 0.3f) continue;
            scale = (1.0f + age * 4.0f) * (1.0f - age / 0.3f);
        }
        const float phase = static_cast<float>(i);
        const glm::vec3 pos = c.position + glm::vec3(0.0f, 0.2f * std::sin(t * 1.7f + phase), 0.0f);
        const float pulse = 1.0f + 0.12f * std::sin(t * 4.0f + phase * 1.7f);
        ModelInstance orb{m_orbModel.get(), glm::scale(glm::translate(glm::mat4(1.0f), pos), glm::vec3(scale * pulse))};
        orb.glowScale = 0.55f; // golden rather than burnt-out white
        s.models.push_back(orb);
        halo(pos, 2.4f * scale * pulse, warm * 0.25f);
        if (!c.collected) {
            particleLights.push_back({glm::length(pos - playerCentre), {pos, warm * 1.5f, 5.0f}});
        }
    }
    std::sort(particleLights.begin(), particleLights.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });
    for (const auto& pl : particleLights) {
        lights.push_back(pl.second);
    }
    if (lights.size() > 8) {
        lights.resize(8);
    }
    s.lights.insert(s.lights.end(), lights.begin(), lights.end());
}

void App::updateTitle(float frameDt) {
    m_titleTimer += frameDt;
    ++m_titleFrames;
    if (m_titleTimer < 0.5f) {
        return;
    }
    char buf[256];
    // The HUD shows the game state now; the title shows performance, for testing optimisations.
    const RenderStats& st = m_renderer->stats();
    std::snprintf(buf, sizeof(buf), "Little Lantern | level %d | seed %u | %.0f fps | %d draw calls | platforms drawn %d/%d | models drawn %d/%d%s%s%s",
                  m_run.levelNumber(), m_options.seed, m_titleFrames / m_titleTimer, st.drawCalls, st.platformsDrawn, st.platformsTotal,
                  st.modelsDrawn, st.modelsTotal, m_frustumCulling ? "" : " | culling OFF",
                  m_shadows ? "" : " | shadows OFF", m_freeCamera ? " | FREE CAMERA" : "");
    m_window.setTitle(buf);
    m_titleTimer = 0.0f;
    m_titleFrames = 0;
}

void App::saveScreenshot(const std::string& path) const {
    const glm::ivec2 size = m_window.framebufferSize();
    const int rowBytes = (size.x * 3 + 3) & ~3; // This part of the code is for the BMP rows are padded to 4 bytes
    std::vector<unsigned char> pixels(static_cast<size_t>(rowBytes) * size.y);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, size.x, size.y, GL_BGR, GL_UNSIGNED_BYTE, pixels.data()); // This part of the code is for the bottom-up, like BMP

    std::ofstream out(path, std::ios::binary);
    const auto put32 = [&](uint32_t v) { out.write(reinterpret_cast<const char*>(&v), 4); };
    const auto put16 = [&](uint16_t v) { out.write(reinterpret_cast<const char*>(&v), 2); };
    out.write("BM", 2);
    put32(54 + static_cast<uint32_t>(pixels.size()));
    put32(0);
    put32(54);
    put32(40);
    put32(static_cast<uint32_t>(size.x));
    put32(static_cast<uint32_t>(size.y));
    put16(1);
    put16(24);
    put32(0);
    put32(static_cast<uint32_t>(pixels.size()));
    put32(2835);
    put32(2835);
    put32(0);
    put32(0);
    out.write(reinterpret_cast<const char*>(pixels.data()), static_cast<std::streamsize>(pixels.size()));
    std::printf("Saved screenshot %s\n", path.c_str());
}

int App::run() {
    double last = m_window.time();
    double accumulator = 0.0;
    int screenshotCount = 0;

    while (!m_window.shouldClose()) {
        const double now = m_window.time();
        float dt = static_cast<float>(std::min(now - last, 0.25)); // This part of the code is for the clamp long frames
        last = now;
        if (m_options.smokeTestFrames > 0) {
            dt = 1.0f / 60.0f; // This part of the code is for the deterministic for automated runs
        }

        m_window.pollEvents();
        handleInput(dt);

        // Fixed-timestep physics: run as many 120 Hz steps as the frame's time covers.
        // The leftover fraction (alpha) blends the player between steps when drawing.
        accumulator += dt;
        while (accumulator >= kFixedStep) {
            fixedUpdate(static_cast<float>(kFixedStep));
            accumulator -= kFixedStep;
        }
        const float alpha = static_cast<float>(accumulator / kFixedStep);
        updateCamera(dt);

        const glm::ivec2 fb = m_window.framebufferSize();
        if (fb.x > 0 && fb.y > 0) { // This part of the code is for the skip rendering while minimised
            m_renderer->render(buildScene(static_cast<float>(now), alpha), fb,
                               RenderSettings{m_wireframe, m_shadows, m_landingMarker, m_frustumCulling});
            if (m_screen == GameScreen) {
                HudState hud;
                hud.lives = m_run.lives();
                hud.maxLives = RunState::kMaxLives;
                hud.level = m_run.levelNumber() - (m_state == State::Won ? 1 : 0); // the level just won, until Enter
                hud.score = m_run.score();
                hud.best = m_run.best();
                hud.gameOver = m_state == State::GameOver;
                hud.enteringName = m_enteringName;
                hud.nameEntry = m_nameEntry;
                hud.highScores = m_highScores.entries();
                hud.newRank = m_newRank;
                hud.bannerTitle = m_bannerTitle;
                hud.bannerText = m_bannerText;
                hud.bannerTime = m_bannerTime;
                hud.message = m_message;
                hud.messageGood = m_messageGood;
                hud.messageTime = m_messageTime;
                hud.crystalsCollected = m_world->collectedCount();
                hud.crystalsTotal = m_world->totalCrystals();
                hud.elapsedSeconds = m_elapsed;
                hud.falls = m_falls;
                hud.seed = m_options.seed;
                hud.portalOpen = m_world->portalOpen();
                hud.lighthouseFuel = m_lighthouse.fraction();
                hud.igniting = m_state == State::Igniting;
                hud.relitLine = story::relitLine(hud.level);
                hud.won = m_state == State::Won;
                hud.lockedMessage = m_lockedMessage;
                hud.muted = m_audio->isMuted();
                m_ui->begin(fb);
                hud::draw(*m_ui, hud, static_cast<float>(now));
                m_ui->end();
            } else {
                m_ui->begin(fb);
                if (m_screen == TitleScreen) {
                    menus::drawTitle(*m_ui, static_cast<float>(now), topScoreText());
                } else if (m_screen == StoryScreen) {
                    menus::drawStory(*m_ui, static_cast<float>(now - m_screenStart));
                } else {
                    menus::drawInstructions(*m_ui, static_cast<float>(now));
                }
                m_ui->end();
            }
        }

        const bool lastSmokeFrame = m_options.smokeTestFrames > 0 && m_frame + 1 >= m_options.smokeTestFrames;
        if (lastSmokeFrame && !m_options.screenshotPath.empty()) {
            saveScreenshot(m_options.screenshotPath);
        }
        if (m_window.input().wasPressed(GLFW_KEY_F12)) {
            saveScreenshot("screenshot_" + std::to_string(++screenshotCount) + ".bmp");
        }

        m_window.swapBuffers();
        m_window.input().endFrame();
        updateTitle(dt);
        ++m_frame;
        if (lastSmokeFrame) {
            const RenderStats& st = m_renderer->stats();
            std::printf("Smoke test finished: level %d, %d frames, %d falls, %d lives, %d/%d crystals | last frame: %d draw calls, "
                        "platforms drawn %d/%d, models drawn %d/%d\n", m_level.levelNumber, m_frame, m_falls, m_run.lives(),
                        m_world->collectedCount(), m_world->totalCrystals(), st.drawCalls,
                        st.platformsDrawn, st.platformsTotal, st.modelsDrawn, st.modelsTotal);
            break;
        }
    }
    return 0;
}

} // This part of the code is for the namespace sr
