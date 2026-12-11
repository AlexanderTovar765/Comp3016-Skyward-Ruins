#include "gfx/Renderer.h"

#include "game/Frustum.h"
#include "game/Primitives.h"
#include "util/Noise.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <string>

namespace sr {

namespace {

// This part of the code is for the lighting setup (linear colour space)
// Lightkeeper update: two moods, blended by RenderScene::worldLight. At night the "sun"
// is a cold moon and the world is lit mostly by point lights (the light particles, the
// player's carried light, the lighthouse). Once a lighthouse is relit, everything warms
// to a golden glow. The light keeps the same direction, so the shadows don't jump.
struct Palette {
    glm::vec3 sun, skyAmbient, groundAmbient, horizon, zenith, below, clouds, fog;
};
const Palette kNight{
    {0.09f, 0.11f, 0.20f},    // moonlight
    {0.012f, 0.016f, 0.035f}, {0.005f, 0.005f, 0.01f},
    {0.05f, 0.07f, 0.16f},    // horizon
    {0.004f, 0.007f, 0.03f},  // zenith
    {0.05f, 0.06f, 0.11f},    // below the horizon
    {0.09f, 0.11f, 0.20f},    // sky clouds
    {0.04f, 0.055f, 0.12f},   // fog
};
const Palette kRelit{
    {0.95f, 0.66f, 0.40f},    // warm golden light
    {0.10f, 0.08f, 0.12f}, {0.07f, 0.04f, 0.03f},
    {0.80f, 0.42f, 0.24f},    // a glowing amber horizon
    {0.05f, 0.07f, 0.20f},    // still night overhead
    {0.36f, 0.22f, 0.18f},
    {0.55f, 0.36f, 0.30f},
    {0.42f, 0.25f, 0.18f},
};
Palette blend(float t) {
    const auto m = [t](const glm::vec3& a, const glm::vec3& b) { return glm::mix(a, b, t); };
    return {m(kNight.sun, kRelit.sun), m(kNight.skyAmbient, kRelit.skyAmbient),
            m(kNight.groundAmbient, kRelit.groundAmbient), m(kNight.horizon, kRelit.horizon),
            m(kNight.zenith, kRelit.zenith), m(kNight.below, kRelit.below),
            m(kNight.clouds, kRelit.clouds), m(kNight.fog, kRelit.fog)};
}
const glm::vec3 kSunDir = glm::normalize(glm::vec3(0.45f, 0.80f, 0.30f));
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
enum Material { MatFlat = 0, MatStone = 1, MatCloudSea = 2, MatGlow = 3 };

// How tall the billows of the cloud sea are, and how much the noise is squeezed sideways:
// the terrain noise makes hills ~100 units across; squeezed by 0.3 they become cloud-sized billows.
constexpr float kCloudSeaRelief = 7.0f;
constexpr float kCloudSeaSqueeze = 0.3f;
constexpr float kCloudSeaWidth = 1100.0f;

} // This part of the code is for the namespace

Renderer::Renderer(const std::string& shaderDir)
    : m_lit(Shader::fromFiles(shaderDir + "lit.vert", shaderDir + "lit.frag")),
      m_sky(Shader::fromFiles(shaderDir + "sky.vert", shaderDir + "sky.frag")),
      m_depth(Shader::fromFiles(shaderDir + "shadow.vert", shaderDir + "shadow.frag")) {
    m_cube = std::make_unique<Mesh>(primitives::cube());
    m_stoneTex = std::make_unique<Texture2D>(makeStoneTexture(256, 11u));   // procedural, no image files
    m_detailTex = std::make_unique<Texture2D>(makeDetailTexture(256, 23u));
    m_shadowMap = std::make_unique<ShadowMap>(kShadowMapSize);

    // Instance buffer for the platforms, connected to the cube's VAO once.
    glGenBuffers(1, &m_instanceBuffer);
    ensureInstanceCapacity(64);
    m_cube->attachInstanceBuffer(m_instanceBuffer);
    glGenVertexArrays(1, &m_emptyVao);

    // This part of the code is for the constant uniforms are set once here, not every frame.
    m_lit.use();
    m_lit.set("uSunDir", kSunDir);
    m_lit.set("uFogDensity", kFogDensity);
    m_lit.set("uShadowMap", static_cast<int>(kShadowUnit));
    m_lit.set("uStoneTex", static_cast<int>(kStoneUnit));
    m_lit.set("uDetailTex", static_cast<int>(kDetailUnit));
    m_lit.set("uShadowTexel", 1.0f / kShadowMapSize);
    m_sky.use();
    m_sky.set("uSunDir", kSunDir);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glEnable(GL_MULTISAMPLE);
}

Renderer::~Renderer() {
    glDeleteBuffers(1, &m_instanceBuffer);
    glDeleteVertexArrays(1, &m_emptyVao);
}

void Renderer::setCloudSea(uint32_t seed, const glm::vec3& centre, float height) {
    // The same Perlin-noise height field that used to be the ground, now shaped and
    // shaded as rolling cloud tops. Same seed as the level, so each level's clouds differ.
    const PerlinNoise noise(seed);
    m_cloudSea = std::make_unique<Mesh>(primitives::terrain(noise, 256, kCloudSeaWidth / kCloudSeaSqueeze, kCloudSeaRelief));
    m_cloudSeaModel = glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(centre.x, height, centre.z)),
                                 glm::vec3(kCloudSeaSqueeze, 1.0f, kCloudSeaSqueeze));
    m_cloudSeaHeight = height;
}

void Renderer::render(const RenderScene& scene, glm::ivec2 framebufferSize, const RenderSettings& settings) {
    m_drawCalls = 0;
    const glm::mat4 viewProj = scene.projection * scene.view;
    cullAndUpload(scene, viewProj, settings);

    // 1. Shadow pass: draw the scene's depth from the sun into the shadow map.
    updateLightMatrix(scene.shadowFocus);
    if (settings.shadows) {
        shadowPass(scene);
    }

    // 2. Main pass, to the window.
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, framebufferSize.x, framebufferSize.y);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    skyPass(scene, viewProj);
    setFrameUniforms(scene, viewProj, settings);
    cloudSeaPass();
    platformPass(scene, viewProj, settings.wireframe);
    glowPass(scene);
    m_stats.drawCalls = m_drawCalls;
}

void Renderer::ensureInstanceCapacity(size_t count) {
    if (count <= m_instanceCapacity) {
        return;
    }
    m_instanceCapacity = std::max(count, m_instanceCapacity * 2);
    glBindBuffer(GL_ARRAY_BUFFER, m_instanceBuffer);
    glBufferData(GL_ARRAY_BUFFER, m_instanceCapacity * sizeof(InstanceData), nullptr, GL_DYNAMIC_DRAW);
}

void Renderer::cullAndUpload(const RenderScene& scene, const glm::mat4& viewProj, const RenderSettings& settings) {
    // Frustum culling: skip anything whose bounding box is entirely outside the view.
    const Frustum frustum(viewProj);
    const AABB unitCube{glm::vec3(-1.0f), glm::vec3(1.0f)};

    m_instances.clear();
    for (const PlatformDraw& p : scene.platforms) { // block 1: every platform (all may cast shadows)
        m_instances.push_back({p.model, p.color, glm::vec4(p.textureOrigin, p.surface)});
    }
    for (const PlatformDraw& p : scene.platforms) { // block 2: only the visible ones
        if (!settings.frustumCulling || frustum.intersects(transformAABB(unitCube, p.model))) {
            m_instances.push_back({p.model, p.color, glm::vec4(p.textureOrigin, p.surface)});
        }
    }
    m_platformCount = scene.platforms.size();
    m_visibleCount = m_instances.size() - m_platformCount;

    m_modelVisible.assign(scene.models.size(), 1);
    int modelsDrawn = static_cast<int>(scene.models.size());
    if (settings.frustumCulling) {
        modelsDrawn = 0;
        for (size_t i = 0; i < scene.models.size(); ++i) {
            const ModelInstance& m = scene.models[i];
            m_modelVisible[i] = frustum.intersects(transformAABB(m.model->bounds(), m.transform)) ? 1 : 0;
            modelsDrawn += m_modelVisible[i];
        }
    }

    // Upload both blocks in one go. Re-allocating ("orphaning") the buffer first lets the
    // driver hand us fresh memory instead of waiting for last frame's draws to finish.
    ensureInstanceCapacity(m_instances.size());
    glBindBuffer(GL_ARRAY_BUFFER, m_instanceBuffer);
    glBufferData(GL_ARRAY_BUFFER, m_instanceCapacity * sizeof(InstanceData), nullptr, GL_DYNAMIC_DRAW);
    if (!m_instances.empty()) {
        glBufferSubData(GL_ARRAY_BUFFER, 0, m_instances.size() * sizeof(InstanceData), m_instances.data());
    }

    m_stats = RenderStats{};
    m_stats.platformsTotal = static_cast<int>(m_platformCount);
    m_stats.platformsDrawn = static_cast<int>(m_visibleCount);
    m_stats.modelsTotal = static_cast<int>(scene.models.size());
    m_stats.modelsDrawn = modelsDrawn;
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
    m_depth.set("uInstanced", true);
    if (m_platformCount > 0) {
        m_cube->drawInstanced(static_cast<GLsizei>(m_platformCount), 0); // every platform, one call
        ++m_drawCalls;
    }
    m_depth.set("uInstanced", false);
    drawModels(m_depth, scene, true, false);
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
    m_lit.set("uSaturation", 1.0f); // full colour unless a model asks for less
    const Palette pal = blend(scene.worldLight);
    m_lit.set("uSunColor", pal.sun);
    m_lit.set("uSkyAmbient", pal.skyAmbient);
    m_lit.set("uGroundAmbient", pal.groundAmbient);
    m_lit.set("uFogColor", pal.fog);
    m_lit.set("uWorldLight", scene.worldLight);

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

void Renderer::glowPass(const RenderScene& scene) {
    if (scene.glows.empty()) {
        return;
    }
    // Additive blending: each glow adds light on top of what's there, so overlapping
    // glows get brighter and the order doesn't matter. The depth test still hides glows
    // behind solid things, but glows don't write depth, so they never hide each other.
    // Halos draw only their front faces (drawing both would double their light); beams
    // draw both sides, so a beam is still visible from inside it.
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    glDepthMask(GL_FALSE);
    m_lit.use();
    m_lit.set("uInstanced", false);
    m_lit.set("uMaterial", static_cast<int>(MatGlow));
    for (const GlowInstance& g : scene.glows) {
        m_lit.set("uModel", g.transform);
        m_lit.set("uEmissive", g.color);
        m_lit.set("uGlowBeam", g.beam);
        m_lit.set("uGlowOrigin", g.origin);
        m_lit.set("uGlowLength", g.length);
        if (g.beam) {
            glDisable(GL_CULL_FACE);
        } else {
            glEnable(GL_CULL_FACE);
        }
        for (const Model::Part& part : g.model->parts()) {
            part.mesh.draw();
            ++m_drawCalls;
        }
    }
    glEnable(GL_CULL_FACE);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void Renderer::cloudSeaPass() {
    if (!m_cloudSea) {
        return;
    }
    // The cloud sea only partly overlaps the shadow map, so it doesn't receive
    // platform shadows (they would pop in and out at the map's edge).
    m_lit.set("uShadowsEnabled", false);
    m_lit.set("uEmissive", glm::vec3(0.0f));
    m_lit.set("uMaterial", static_cast<int>(MatCloudSea));
    m_lit.set("uModel", m_cloudSeaModel);
    m_lit.set("uColor", glm::vec4(1.0f));
    m_lit.set("uSpecular", 0.0f);
    m_lit.set("uShininess", 8.0f);
    m_lit.set("uCloudSeaHeight", m_cloudSeaHeight);
    m_lit.set("uCloudSeaRelief", kCloudSeaRelief);
    m_cloudSea->draw();
    ++m_drawCalls;
}

void Renderer::drawModels(const Shader& shader, const RenderScene& scene, bool depthOnly, bool cull) {
    if (!depthOnly) {
        shader.set("uMaterial", static_cast<int>(MatFlat));
        shader.set("uSpecular", 0.35f);
        shader.set("uShininess", 48.0f);
    }
    for (size_t i = 0; i < scene.models.size(); ++i) {
        const ModelInstance& inst = scene.models[i];
        if (cull && !m_modelVisible[i]) {
            continue; // off-screen
        }
        shader.set("uModel", inst.transform);
        if (!depthOnly) {
            shader.set("uSaturation", inst.saturation);
        }
        // A model is made of parts (one per material), each with its own colours from the .mtl file.
        for (const Model::Part& part : inst.model->parts()) {
            if (!depthOnly) {
                shader.set("uColor", glm::vec4(part.diffuse * inst.tint, 1.0f));
                shader.set("uEmissive", part.emissive * inst.tint * inst.glowScale + inst.extraEmissive);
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
    const Palette pal = blend(scene.worldLight);
    m_sky.set("uHorizonColor", pal.horizon);
    m_sky.set("uZenithColor", pal.zenith);
    m_sky.set("uBelowColor", pal.below);
    m_sky.set("uCloudColor", pal.clouds);
    m_sky.set("uWorldLight", scene.worldLight);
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
    m_lit.set("uEmissive", glm::vec3(0.0f));
    m_lit.set("uInstanced", true);
    if (m_visibleCount > 0) {
        // Every visible platform in one draw call, reading the second block of the instance buffer.
        m_cube->drawInstanced(static_cast<GLsizei>(m_visibleCount), static_cast<GLuint>(m_platformCount));
        ++m_drawCalls;
    }
    m_lit.set("uInstanced", false);
    drawModels(m_lit, scene, false, true); // robot, crystals and portal
    if (wireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
}

} // This part of the code is for the namespace sr
