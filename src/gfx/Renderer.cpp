#include "gfx/Renderer.h"

#include "game/Primitives.h"

namespace sr {

namespace {

// This part of the code is for the lighting setup (linear colour space)
const glm::vec3 kSunDir = glm::normalize(glm::vec3(0.45f, 0.80f, 0.30f));
const glm::vec3 kSunColor(1.55f, 1.42f, 1.25f);
const glm::vec3 kSkyAmbient(0.17f, 0.22f, 0.33f);
const glm::vec3 kGroundAmbient(0.10f, 0.08f, 0.06f);
const glm::vec3 kHorizon(0.80f, 0.90f, 1.05f);
const glm::vec3 kZenith(0.18f, 0.40f, 0.95f);
const glm::vec3 kFogColor(0.70f, 0.80f, 0.95f);
constexpr float kFogDensity = 0.0035f;

} // This part of the code is for the namespace

Renderer::Renderer(const std::string& shaderDir)
    : m_lit(Shader::fromFiles(shaderDir + "lit.vert", shaderDir + "lit.frag")),
      m_sky(Shader::fromFiles(shaderDir + "sky.vert", shaderDir + "sky.frag")) {
    m_cube = std::make_unique<Mesh>(primitives::cube());
    glGenVertexArrays(1, &m_emptyVao);

    // This part of the code is for the constant uniforms are set once here, not every frame.
    m_lit.use();
    m_lit.set("uSunDir", kSunDir);
    m_lit.set("uSunColor", kSunColor);
    m_lit.set("uSkyAmbient", kSkyAmbient);
    m_lit.set("uGroundAmbient", kGroundAmbient);
    m_lit.set("uFogColor", kFogColor);
    m_lit.set("uFogDensity", kFogDensity);
    m_sky.use();
    m_sky.set("uSunDir", kSunDir);
    m_sky.set("uHorizonColor", kHorizon);
    m_sky.set("uZenithColor", kZenith);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glEnable(GL_MULTISAMPLE);
}

Renderer::~Renderer() {
    glDeleteVertexArrays(1, &m_emptyVao);
}

void Renderer::render(const RenderScene& scene, glm::ivec2 framebufferSize, bool wireframe) {
    m_drawCalls = 0;
    glViewport(0, 0, framebufferSize.x, framebufferSize.y);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    const glm::mat4 viewProj = scene.projection * scene.view;
    skyPass(scene, viewProj);
    platformPass(scene, viewProj, wireframe);
}

void Renderer::skyPass(const RenderScene& scene, const glm::mat4& viewProj) {
    // This part of the code is for the drawn first, without depth, so everything else draws over it.
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    m_sky.use();
    m_sky.set("uInvViewProj", glm::inverse(viewProj));
    m_sky.set("uCameraPos", scene.cameraPos);
    m_sky.set("uTime", scene.time);
    glBindVertexArray(m_emptyVao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    ++m_drawCalls;
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
}

void Renderer::platformPass(const RenderScene& scene, const glm::mat4& viewProj, bool wireframe) {
    if (wireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }
    m_lit.use();
    m_lit.set("uViewProj", viewProj);
    m_lit.set("uCameraPos", scene.cameraPos);
    for (const PlatformDraw& p : scene.platforms) {
        m_lit.set("uModel", p.model);
        m_lit.set("uColor", p.color);
        m_lit.set("uEmissive", p.emissive);
        m_cube->draw();
        ++m_drawCalls;
    }
    if (wireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
}

} // This part of the code is for the namespace sr
