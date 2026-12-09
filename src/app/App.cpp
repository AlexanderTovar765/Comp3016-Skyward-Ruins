#include "app/App.h"
#include "app/Hud.h"
#include "app/Menus.h"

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
constexpr float kPortalRadius = 1.4f;         // distance from the portal's centre that counts as entering it
constexpr float kHeartPickupRadius = 1.2f;    // distance from the player's centre that collects a heart
constexpr float kIceTraction = 0.12f;         // how much grip the player has on ice (1 = normal)
constexpr float kBannerTime = 3.0f;           // how long "LEVEL N" stays on screen
constexpr float kNewTypeBannerTime = 6.0f;    // longer when it introduces a new platform type

glm::vec4 platformColour(const PlatformDesc& p, size_t index) {
    switch (p.type) {
    case PlatformType::Start:  return {0.30f, 0.55f, 0.30f, 1.0f};
    case PlatformType::Moving: return {0.25f, 0.42f, 0.85f, 1.0f};
    case PlatformType::Bounce: return {0.95f, 0.45f, 0.10f, 1.0f};
    case PlatformType::Goal:   return {0.55f, 0.35f, 0.90f, 1.0f};
    case PlatformType::Crumbling: return {0.70f, 0.38f, 0.26f, 1.0f}; // cracked clay
    case PlatformType::Lift:   return {0.15f, 0.68f, 0.60f, 1.0f};    // teal
    case PlatformType::Cloud:  return {0.66f, 0.54f, 1.00f, 1.0f};    // lavender, to stand out from the white cloud sea
    case PlatformType::Ice:    return {0.62f, 0.86f, 1.00f, 1.0f};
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
        case PlatformType::Crumbling: title = "NEW: CRUMBLING PLATFORMS"; text = "THEY SHAKE, THEN FALL AWAY - KEEP MOVING"; break;
        case PlatformType::Lift:      title = "NEW: LIFTS"; text = "THEY RISE AND SINK - TIME YOUR JUMP"; break;
        case PlatformType::Cloud:     title = "NEW: CLOUD PLATFORMS"; text = "THEY FLICKER, THEN VANISH FOR A MOMENT"; break;
        default:                      title = "NEW: ICE"; text = "SLIPPERY - HARD TO STOP AND TURN"; break;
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
      m_window(WindowConfig{options.width, options.height, "Skyward Ruins", options.vsync, false, true, 4}),
      m_generator(m_physics),
      m_camera({0.0f, 9.0f, 16.0f}, 0.0f, -0.4f),
      m_player(m_physics) {
    m_renderer = std::make_unique<Renderer>(resourceRoot + "shaders/");
    m_robotModel = std::make_unique<Model>(resourceRoot + "assets/models/player.obj");
    m_crystalModel = std::make_unique<Model>(resourceRoot + "assets/models/crystal.obj");
    m_portalModel = std::make_unique<Model>(resourceRoot + "assets/models/portal.obj");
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
    } else {
        enterScreen(TitleScreen);
    }

    std::printf(
        "\nControls\n"
        "  WASD / arrows    move             Space  jump (hold for higher)\n"
        "  Mouse / Q E      orbit camera     Scroll zoom           Tab  free / capture the mouse\n"
        "  R                restart level    N / B  next / previous seed (Enter after winning)\n"
        "  Goal: collect every crystal, then enter the portal on the purple platform\n"
        "  You have 3 lives; your score is the number of levels you clear\n"
        "  F2               free-fly camera (WASD fly, E / Q up / down, Shift faster)\n"
        "  F1               wireframe        F3     shadows on/off  F4  landing marker on/off\n"
        "  F5               frustum culling on/off            M      mute\n"
        "  F12              screenshot       Esc    back to the title screen\n\n");
}

void App::enterScreen(int screen) {
    m_screen = screen;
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

    if (m_screen == TitleScreen) {
        if (next) enterScreen(InstructionsScreen);
        else if (back) m_window.requestClose(); // Esc on the title screen quits
    } else if (m_screen == InstructionsScreen) {
        if (next) enterScreen(GameScreen);
        else if (back) enterScreen(TitleScreen);
    }
}

void App::generate(uint32_t seed) {
    m_options.seed = seed;
    m_level = m_generator.generate(seed, m_run.levelNumber());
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

    m_bannerTitle = "LEVEL " + std::to_string(m_level.levelNumber);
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
        showMessage(m_run.gainLife() ? "+1 LIFE" : "LIVES FULL", true);
    }

    // Crystals: collected by touching them.
    const int before = m_world->collectedCount();
    if (m_world->collectNear(m_player.centre(), kCrystalPickupRadius) > 0) {
        m_audio->play(Sound::Collect);
        std::printf("Crystal %d / %d\n", m_world->collectedCount(), m_world->totalCrystals());
        if (m_world->portalOpen() && before < m_world->totalCrystals()) {
            m_audio->play(Sound::PortalOpen);
            std::printf("All crystals collected - the portal is open!\n");
        }
    }

    // Portal: entering it wins the level, but only once it is open.
    m_lockedMessage = std::max(0.0f, m_lockedMessage - dt);
    const bool atPortal = glm::length(m_player.centre() - m_world->portalPosition()) < kPortalRadius;
    if (atPortal && !m_world->portalOpen() && m_lockedMessage <= 0.0f) {
        m_lockedMessage = 2.5f; // tell the player why nothing happened
    }
    if (atPortal && m_world->portalOpen()) {
        m_state = State::Won;
        m_run.levelCleared(); // +1 score; the next level will be one harder
        m_audio->play(Sound::Win);
        std::printf("Level complete in %.1f s with %d falls. Score %d. Press Enter for the next level.\n",
                    m_elapsed, m_falls, m_run.score());
    }

    // Fell off the level: lose a life, then back to the checkpoint, or game over.
    if (m_player.centre().y < m_level.killHeight) {
        ++m_falls;
        if (m_run.loseLife()) {
            gameOver();
            m_audio->play(Sound::GameOver);
            std::printf("Game over - levels cleared: %d (best %d)\n", m_run.score(), m_run.best());
        } else {
            m_audio->play(Sound::Fall);
            showMessage(m_run.lives() == 1 ? "LAST LIFE!" : std::to_string(m_run.lives()) + " LIVES LEFT", false);
            respawn();
        }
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
        PlatformDraw d{model, platformColour(p, i)};
        // Warning flash: a crumbling platform about to fall, or a cloud about to vanish.
        const float warning = m_world->platformWarning(i);
        d.color = glm::mix(d.color, glm::vec4(1.0f, 0.35f, 0.25f, 1.0f), 0.55f * warning);
        d.textureOrigin = p.centre; // keeps the texture still on the platform as it moves
        d.surface = p.type == PlatformType::Cloud ? 1.0f : p.type == PlatformType::Ice ? 2.0f : 0.0f;
        s.platforms.push_back(d);
    }

    // Player: the robot model, turned to face where it's going. Its position is blended
    // between the last two physics steps so movement looks smooth at any frame rate.
    const glm::vec3 centre = glm::mix(m_prevPlayerCentre, m_player.centre(), alpha);
    const glm::vec3 feet = centre - glm::vec3(0.0f, m_player.halfExtents().y, 0.0f); // the model's origin is at its feet
    glm::mat4 robot = glm::translate(glm::mat4(1.0f), feet);
    robot = glm::rotate(robot, m_player.facingYaw(), glm::vec3(0.0f, 1.0f, 0.0f));
    // Squash & stretch: shorter and wider on landing, taller and thinner on take-off.
    robot = glm::scale(robot, glm::vec3(1.0f + m_squash * 0.5f, 1.0f - m_squash, 1.0f + m_squash * 0.5f));
    s.models.push_back({m_robotModel.get(), robot});
    s.shadowFocus = centre; // the shadow map follows the player
    s.playerFeet = feet;    // for the landing marker

    addCrystalsAndPortal(s);
    return s;
}

void App::addCrystalsAndPortal(RenderScene& s) const {
    const float t = m_world->time();
    const glm::vec3 playerCentre = m_player.centre();

    // Crystals bob and spin; a collected crystal swells and shrinks away over 0.3 s.
    // Each uncollected crystal is also a small light; the nearest ones are used (the shader allows 8).
    std::vector<std::pair<float, PointLight>> crystalLights;
    const auto& crystals = m_world->crystals();
    for (size_t i = 0; i < crystals.size(); ++i) {
        const Level::Crystal& c = crystals[i];
        float scale = 1.0f;
        if (c.collected) {
            const float age = t - c.collectedAt;
            if (age > 0.3f) continue;
            scale = (1.0f + age * 4.0f) * (1.0f - age / 0.3f);
        }
        const float phase = static_cast<float>(i);
        const glm::vec3 pos = c.position + glm::vec3(0.0f, 0.15f * std::sin(t * 2.0f + phase), 0.0f);
        glm::mat4 m = glm::translate(glm::mat4(1.0f), pos);
        m = glm::rotate(m, t * 1.5f + phase, glm::vec3(0.0f, 1.0f, 0.0f));
        s.models.push_back({m_crystalModel.get(), glm::scale(m, glm::vec3(scale))});
        if (!c.collected) {
            crystalLights.push_back({glm::length(pos - playerCentre), {pos, glm::vec3(0.25f, 0.85f, 1.1f) * 1.6f, 5.0f}});
        }
    }

    // Extra-life hearts: spin and bob above the end of bonus paths, with a soft red light.
    std::vector<std::pair<float, PointLight>> heartLights;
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
        glm::mat4 m = glm::translate(glm::mat4(1.0f), pos);
        m = glm::rotate(m, t * 2.0f, glm::vec3(0.0f, 1.0f, 0.0f));
        m = glm::scale(m, glm::vec3(scale * (1.0f + 0.08f * std::sin(t * 6.0f)))); // a gentle heartbeat
        s.models.push_back({m_heartModel.get(), m});
        if (!h.collected) {
            s.lights.push_back({pos, glm::vec3(1.4f, 0.25f, 0.35f), 5.0f});
        }
    }

    // Portal: grey and slow while locked; purple, glowing and spinning faster once every
    // crystal is collected. It also lights its platform (red while locked).
    const bool open = m_world->portalOpen();
    glm::mat4 portal = glm::translate(glm::mat4(1.0f), m_world->portalPosition());
    portal = glm::rotate(portal, m_world->portalYaw(), glm::vec3(0.0f, 1.0f, 0.0f));
    portal = glm::rotate(portal, t * (open ? 1.5f : 0.3f), glm::vec3(0.0f, 0.0f, 1.0f));
    ModelInstance portalInst{m_portalModel.get(), portal};
    portalInst.tint = open ? glm::vec3(1.0f) : glm::vec3(0.6f);
    portalInst.extraEmissive = open ? glm::vec3(0.25f, 0.1f, 0.5f) * (0.8f + 0.2f * std::sin(t * 4.0f))
                                    : glm::vec3(0.06f, 0.0f, 0.0f);
    portalInst.glowScale = open ? 1.0f : 0.0f;  // a locked portal's centre is dark, not glowing
    portalInst.saturation = open ? 1.0f : 0.1f; // and nearly grey, so "locked" reads at a glance
    s.models.push_back(portalInst);
    s.lights.push_back({m_world->portalPosition(), open ? glm::vec3(0.8f, 0.4f, 1.6f) : glm::vec3(0.5f, 0.08f, 0.05f), 9.0f});

    std::sort(crystalLights.begin(), crystalLights.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });
    for (size_t i = 0; i < crystalLights.size() && s.lights.size() < 8; ++i) {
        s.lights.push_back(crystalLights[i].second);
    }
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
    std::snprintf(buf, sizeof(buf), "Skyward Ruins | level %d | seed %u | %.0f fps | %d draw calls | platforms drawn %d/%d | models drawn %d/%d%s%s%s",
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
