#include "gfx/Renderer.h"

#include "game/Primitives.h"
#include "util/Noise.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <string>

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
constexpr float kFogDensity = 0.0026f;

// Shadows: a 2048x2048 depth map covering a 64x64 area around the player.
constexpr int kShadowMapSize = 2048;
constexpr float kShadowExtent = 32.0f; // half-width of the shadowed area
constexpr float kShadowDepth = 90.0f;  // how far the sun's view reaches in front and behind

// Texture units used by lit.frag
constexpr GLuint kShadowUnit = 0;
constexpr GLuint kStoneUnit = 1;
constexpr GLuint kDetailUnit = 2;

// Must match the MAT_ constants in lit.frag
enum Material { MatFlat = 0, MatStone = 1, MatTerrain = 2, MatWater = 3 };

// The landscape sits far below the floating platforms.
constexpr float kTerrainHeight = -45.0f;
constexpr float kWaterHeight = -55.0f;

} // This part of the code is for the namespace

Renderer::Renderer(const std::string& shaderDir)
    : m_lit(Shader::fromFiles(shaderDir + "lit.vert", shaderDir + "lit.frag")),
      m_sky(Shader::fromFiles(shaderDir + "sky.vert", shaderDir + "sky.frag")),
      m_depth(Shader::fromFiles(shaderDir + "shadow.vert", shaderDir + "shadow.frag")) {
    m_cube = std::make_unique<Mesh>(primitives::cube());
    m_water = std::make_unique<Mesh>(primitives::plane(1400.0f, 64));
    m_stoneTex = std::make_unique<Texture2D>(makeStoneTexture(256, 11u));   // procedural, no image files
    m_detailTex = std::make_unique<Texture2D>(makeDetailTexture(256, 23u));
    m_shadowMap = std::make_unique<ShadowMap>(kShadowMapSize);
    glGenVertexArrays(1, &m_emptyVao);

    // This part of the code is for the constant uniforms are set once here, not every frame.
    m_lit.use();
    m_lit.set("uSunDir", kSunDir);
    m_lit.set("uSunColor", kSunColor);
    m_lit.set("uSkyAmbient", kSkyAmbient);
    m_lit.set("uGroundAmbient", kGroundAmbient);
    m_lit.set("uFogColor", kFogColor);
    m_lit.set("uFogDensity", kFogDensity);
    m_lit.set("uShadowMap", static_cast<int>(kShadowUnit));
    m_lit.set("uStoneTex", static_cast<int>(kStoneUnit));
    m_lit.set("uDetailTex", static_cast<int>(kDetailUnit));
    m_lit.set("uShadowTexel", 1.0f / kShadowMapSize);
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

void Renderer::setTerrain(uint32_t seed, const glm::vec3& centre) {
    const PerlinNoise noise(seed); // same seed as the level, so each level has its own landscape
    m_terrain = std::make_unique<Mesh>(primitives::terrain(noise, 220, 900.0f, 16.0f));
    m_terrainModel = glm::translate(glm::mat4(1.0f), glm::vec3(centre.x, kTerrainHeight, centre.z));
    m_waterModel = glm::translate(glm::mat4(1.0f), glm::vec3(centre.x, kWaterHeight, centre.z));
}

void Renderer::render(const RenderScene& scene, glm::ivec2 framebufferSize, const RenderSettings& settings) {
    m_drawCalls = 0;

    // 1. Shadow pass: draw the scene's depth from the sun into the shadow map.
    updateLightMatrix(scene.shadowFocus);
    if (settings.shadows) {
        shadowPass(scene);
    }

    // 2. Main pass, to the window.
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, framebufferSize.x, framebufferSize.y);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    const glm::mat4 viewProj = scene.projection * scene.view;
    skyPass(scene, viewProj);
    setFrameUniforms(scene, viewProj, settings);
    terrainPass();
    platformPass(scene, viewProj, settings.wireframe);
}

void Renderer::updateLightMatrix(const glm::vec3& focus) {
    // An orthographic (parallel) view along the sun's direction, following the player.
    // Its centre is snapped to whole shadow-map texels so shadow edges don't shimmer
    // as the player moves.
    const glm::mat4 lightView = glm::lookAt(glm::vec3(0.0f), -kSunDir, glm::vec3(0.0f, 1.0f, 0.0f));
    glm::vec3 c = glm::vec3(lightView * glm::vec4(focus, 1.0f));
    const float texel = 2.0f * kShadowExtent / kShadowMapSize;
    c.x = std::floor(c.x / texel) * texel;
    c.y = std::floor(c.y / texel) * texel;
    const glm::mat4 proj = glm::ortho(c.x - kShadowExtent, c.x + kShadowExtent,
                                      c.y - kShadowExtent, c.y + kShadowExtent,
                                      -c.z - kShadowDepth, -c.z + kShadowDepth);
    m_lightViewProj = proj * lightView;
}

void Renderer::shadowPass(const RenderScene& scene) {
    m_shadowMap->beginWrite();
    // Back faces go into the shadow map: removes most "shadow acne" on lit faces.
    glCullFace(GL_FRONT);
    m_depth.use();
    m_depth.set("uLightViewProj", m_lightViewProj);
    for (const PlatformDraw& p : scene.platforms) {
        m_depth.set("uModel", p.model);
        m_cube->draw();
        ++m_drawCalls;
    }
    drawModels(m_depth, scene, true);
    glCullFace(GL_BACK);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Renderer::setFrameUniforms(const RenderScene& scene, const glm::mat4& viewProj, const RenderSettings& settings) {
    m_lit.use();
    m_lit.set("uViewProj", viewProj);
    m_lit.set("uLightViewProj", m_lightViewProj);
    m_lit.set("uCameraPos", scene.cameraPos);
    m_lit.set("uTime", scene.time);
    m_shadowsOn = settings.shadows;
    m_lit.set("uShadowsEnabled", settings.shadows);
    m_lit.set("uLandingMarker", settings.landingMarker);
    m_lit.set("uPlayerFeet", scene.playerFeet);

    const int lightCount = static_cast<int>(std::min<size_t>(scene.lights.size(), 8));
    m_lit.set("uPointLightCount", lightCount);
    for (int i = 0; i < lightCount; ++i) {
        const std::string idx = "[" + std::to_string(i) + "]";
        m_lit.set("uPointLightPos" + idx, scene.lights[i].position);
        m_lit.set("uPointLightColor" + idx, scene.lights[i].color);
        m_lit.set("uPointLightRadius" + idx, scene.lights[i].radius);
    }

    m_shadowMap->bindTexture(kShadowUnit);
    m_stoneTex->bind(kStoneUnit);
    m_detailTex->bind(kDetailUnit);
}

void Renderer::terrainPass() {
    if (!m_terrain) {
        return;
    }
    // The terrain only partly overlaps the shadow map, so it doesn't receive
    // platform shadows (they would pop in and out at the map's edge).
    m_lit.set("uShadowsEnabled", false);
    m_lit.set("uEmissive", glm::vec3(0.0f));

    m_lit.set("uMaterial", static_cast<int>(MatTerrain));
    m_lit.set("uModel", m_terrainModel);
    m_lit.set("uColor", glm::vec4(1.0f));
    m_lit.set("uSpecular", 0.02f);
    m_lit.set("uShininess", 16.0f);
    m_terrain->draw();
    ++m_drawCalls;

    m_lit.set("uMaterial", static_cast<int>(MatWater));
    m_lit.set("uModel", m_waterModel);
    m_lit.set("uColor", glm::vec4(0.05f, 0.18f, 0.28f, 1.0f));
    m_lit.set("uSpecular", 0.9f);
    m_lit.set("uShininess", 96.0f);
    m_water->draw();
    ++m_drawCalls;
}

void Renderer::drawModels(const Shader& shader, const RenderScene& scene, bool depthOnly) {
    if (!depthOnly) {
        shader.set("uMaterial", static_cast<int>(MatFlat));
        shader.set("uSpecular", 0.35f);
        shader.set("uShininess", 48.0f);
    }
    for (const ModelInstance& inst : scene.models) {
        shader.set("uModel", inst.transform);
        // A model is made of parts (one per material), each with its own colours from the .mtl file.
        for (const Model::Part& part : inst.model->parts()) {
            if (!depthOnly) {
                shader.set("uColor", glm::vec4(part.diffuse * inst.tint, 1.0f));
                shader.set("uEmissive", part.emissive * inst.tint + inst.extraEmissive);
            }
            part.mesh.draw();
            ++m_drawCalls;
        }
    }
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
    m_lit.set("uShadowsEnabled", m_shadowsOn);
    m_lit.set("uMaterial", static_cast<int>(MatStone));
    m_lit.set("uSpecular", 0.08f);
    m_lit.set("uShininess", 16.0f);
    for (const PlatformDraw& p : scene.platforms) {
        m_lit.set("uModel", p.model);
        m_lit.set("uColor", p.color);
        m_lit.set("uEmissive", p.emissive);
        m_cube->draw();
        ++m_drawCalls;
    }
    drawModels(m_lit, scene, false); // robot, crystals and portal
    if (wireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
}

} // This part of the code is for the namespace sr
