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
      m_camera({0.0f, 9.0f, 16.0f}, 0.0f, -0.4f) {
    m_renderer = std::make_unique<Renderer>(resourceRoot + "shaders/");
    m_window.setMouseCaptured(m_options.smokeTestFrames == 0);
    generate(m_options.seed);

    std::printf(
        "\nControls\n"
        "  Mouse            look around      Tab   free / capture the mouse\n"
        "  WASD             fly              E / Q fly up / down   Shift  fly faster\n"
        "  N / B            next / previous seed\n"
        "  F1               wireframe        F12   screenshot      Esc    quit\n\n");
}

void App::generate(uint32_t seed) {
    m_options.seed = seed;
    m_level = m_generator.generate(seed);
    std::printf("Seed %u: %zu platforms, %zu crystal spots\n", seed, m_level.platforms.size(), m_level.crystals.size());
}

void App::handleInput(float dt) {
    const Input& in = m_window.input();

    if (in.wasPressed(GLFW_KEY_ESCAPE)) m_window.requestClose();
    if (in.wasPressed(GLFW_KEY_TAB)) m_window.setMouseCaptured(!m_window.mouseCaptured());
    if (in.wasPressed(GLFW_KEY_N)) generate(m_options.seed + 1);
    if (in.wasPressed(GLFW_KEY_B) && m_options.seed > 1) generate(m_options.seed - 1);
    if (in.wasPressed(GLFW_KEY_F1)) m_wireframe = !m_wireframe;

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

RenderScene App::buildScene(float time) const {
    RenderScene s;
    s.view = m_camera.view();
    s.projection = m_camera.projection(m_window.aspect());
    s.cameraPos = m_camera.position();
    s.time = time;

    s.platforms.reserve(m_level.platforms.size());
    for (size_t i = 0; i < m_level.platforms.size(); ++i) {
        const PlatformDesc& p = m_level.platforms[i];
        // This part of the code is for the cube mesh spans -1..1, so scaling by the half-extents gives the platform's size.
        const glm::mat4 model = glm::scale(glm::translate(glm::mat4(1.0f), p.centre), p.halfExtents);
        s.platforms.push_back({model, platformColour(p, i)});
    }
    return s;
}

void App::updateTitle(float frameDt) {
    m_titleTimer += frameDt;
    ++m_titleFrames;
    if (m_titleTimer < 0.5f) {
        return;
    }
    char buf[160];
    std::snprintf(buf, sizeof(buf), "Skyward Ruins | seed %u | %zu platforms | %.0f fps | %d draw calls",
                  m_options.seed, m_level.platforms.size(), m_titleFrames / m_titleTimer, m_renderer->drawCalls());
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
    int frame = 0;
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

        const glm::ivec2 fb = m_window.framebufferSize();
        if (fb.x > 0 && fb.y > 0) { // This part of the code is for the skip rendering while minimised
            m_renderer->render(buildScene(static_cast<float>(now)), fb, m_wireframe);
        }

        const bool lastSmokeFrame = m_options.smokeTestFrames > 0 && frame + 1 >= m_options.smokeTestFrames;
        if (lastSmokeFrame && !m_options.screenshotPath.empty()) {
            saveScreenshot(m_options.screenshotPath);
        }
        if (m_window.input().wasPressed(GLFW_KEY_F12)) {
            saveScreenshot("screenshot_" + std::to_string(++screenshotCount) + ".bmp");
        }

        m_window.swapBuffers();
        m_window.input().endFrame();
        updateTitle(dt);
        ++frame;
        if (lastSmokeFrame) {
            std::printf("Smoke test finished: %d frames\n", frame);
            break;
        }
    }
    return 0;
}

} // This part of the code is for the namespace sr
