#include "app/App.h"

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

glm::vec4 platformColour(const PlatformDesc& p, size_t index) {
    switch (p.type) {
    case PlatformType::Start:  return {0.30f, 0.55f, 0.30f, 1.0f};
    case PlatformType::Moving: return {0.25f, 0.42f, 0.85f, 1.0f};
    case PlatformType::Bounce: return {0.95f, 0.45f, 0.10f, 1.0f};
    case PlatformType::Goal:   return {0.55f, 0.35f, 0.90f, 1.0f};
    case PlatformType::Normal: break;
    }
    // This part of the code is for the slight per-platform variation so the path doesn't look copy-pasted.
    const float v = 0.86f + 0.14f * std::sin(static_cast<float>(index) * 12.9898f);
    return {0.66f * v, 0.58f * v, 0.46f * v, 1.0f};
}

} //This part of the code is for the namespace

App::App(const AppOptions& options, const std::string& resourceRoot)
    : m_options(options),
      m_window(WindowConfig{options.width, options.height, "Skyward Ruins", options.vsync, false, true, 4}),
      m_generator(m_physics),
      m_camera({0.0f, 9.0f, 16.0f}, 0.0f, -0.4f),
      m_player(m_physics) {
    m_renderer = std::make_unique<Renderer>(resourceRoot + "shaders/");
    m_window.setMouseCaptured(m_options.smokeTestFrames == 0);
    generate(m_options.seed);

    std::printf(
        "\nControls\n"
        "  WASD / arrows    move             Space  jump (hold for higher)\n"
        "  Mouse / Q E      orbit camera     Scroll zoom           Tab  free / capture the mouse\n"
        "  R                back to start    N / B  next / previous seed\n"
        "  F2               free-fly camera (WASD fly, E / Q up / down, Shift faster)\n"
        "  F1               wireframe        F12    screenshot     Esc  quit\n\n");
}

void App::generate(uint32_t seed) {
    m_options.seed = seed;
    m_level = m_generator.generate(seed);
    std::printf("Seed %u: %zu platforms, %zu crystal spots\n", seed, m_level.platforms.size(), m_level.crystals.size());

    // The Level moves the moving platforms and gives the player their collision boxes.
    m_world = std::make_unique<Level>(m_level);

    m_checkpoint = m_level.spawn;
    m_falls = 0;
    respawn();
    m_orbit.setYaw(0.0f);
    m_orbit.snapTo(m_player.centre() + kCameraTargetOffset);
}

void App::respawn() {
    m_player.reset(m_checkpoint);
    m_prevPlayerCentre = m_player.centre();
}

void App::handleInput(float dt) {
    const Input& in = m_window.input();

    if (in.wasPressed(GLFW_KEY_ESCAPE)) m_window.requestClose();
    if (in.wasPressed(GLFW_KEY_TAB)) m_window.setMouseCaptured(!m_window.mouseCaptured());
    if (in.wasPressed(GLFW_KEY_N)) generate(m_options.seed + 1);
    if (in.wasPressed(GLFW_KEY_B) && m_options.seed > 1) generate(m_options.seed - 1);
    if (in.wasPressed(GLFW_KEY_F1)) m_wireframe = !m_wireframe;
    if (in.wasPressed(GLFW_KEY_F2)) m_freeCamera = !m_freeCamera;
    if (in.wasPressed(GLFW_KEY_R)) {
        m_checkpoint = m_level.spawn;
        respawn();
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
    const PlayerInput input = gatherPlayerInput();
    m_jumpQueued = false;
    const PlayerEvents events = m_player.update(dt, input, m_world->colliders(), m_world->colliderDeltas());

    // Bounce pads: landing on one launches the player much higher than a jump.
    // The generator already plans the next platform for this bigger arc.
    if (events.landed && m_player.groundIndex() >= 0 &&
        m_level.platforms[m_player.groundIndex()].type == PlatformType::Bounce) {
        m_player.launch(m_physics.bounceSpeed);
    }

    // Checkpoint: the last start or normal platform the player stood on.
    if (m_player.isGrounded() && m_player.groundIndex() >= 0) {
        const PlatformDesc& p = m_level.platforms[m_player.groundIndex()];
        if (p.type == PlatformType::Start || p.type == PlatformType::Normal) {
            m_checkpoint = glm::vec3(p.centre.x, p.top(), p.centre.z);
        }
    }

    // Fell off the level: back to the checkpoint.
    if (m_player.centre().y < m_level.killHeight) {
        ++m_falls;
        respawn();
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
        // This part of the code is for the cube mesh spans -1..1, so scaling by the half-extents gives the platform's size.
        // Moving platforms are drawn blended between physics steps, like the player.
        const glm::mat4 model = glm::scale(glm::translate(glm::mat4(1.0f), m_world->platformCentre(i, alpha)), p.halfExtents);
        s.platforms.push_back({model, platformColour(p, i)});
    }

    // Player: a box for now (the robot model arrives in milestone 4), plus a dark
    // "visor" on the front so you can see which way it faces. Its position is blended
    // between the last two physics steps so movement looks smooth at any frame rate.
    const glm::vec3 centre = glm::mix(m_prevPlayerCentre, m_player.centre(), alpha);
    glm::mat4 body = glm::translate(glm::mat4(1.0f), centre);
    body = glm::rotate(body, m_player.facingYaw(), glm::vec3(0.0f, 1.0f, 0.0f));
    s.platforms.push_back({glm::scale(body, m_player.halfExtents()), {0.85f, 0.12f, 0.15f, 1.0f}});
    const glm::vec3 visorSize(0.22f, 0.10f, 0.04f);
    const glm::mat4 visor = glm::translate(body, glm::vec3(0.0f, 0.38f, m_player.halfExtents().z + visorSize.z));
    s.platforms.push_back({glm::scale(visor, visorSize), {0.05f, 0.08f, 0.12f, 1.0f}});
    return s;
}

void App::updateTitle(float frameDt) {
    m_titleTimer += frameDt;
    ++m_titleFrames;
    if (m_titleTimer < 0.5f) {
        return;
    }
    char buf[200];
    std::snprintf(buf, sizeof(buf), "Skyward Ruins | seed %u | %zu platforms | falls %d | %.0f fps | %d draw calls%s",
                  m_options.seed, m_level.platforms.size(), m_falls, m_titleFrames / m_titleTimer,
                  m_renderer->drawCalls(), m_freeCamera ? " | FREE CAMERA" : "");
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
            m_renderer->render(buildScene(static_cast<float>(now), alpha), fb, m_wireframe);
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
            std::printf("Smoke test finished: %d frames, %d falls\n", m_frame, m_falls);
            break;
        }
    }
    return 0;
}

} // This part of the code is for the namespace sr
