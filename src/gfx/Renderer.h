#pragma once
#include "gfx/Mesh.h"
#include "gfx/Model.h"
#include "gfx/Shader.h"
#include "gfx/ShadowMap.h"
#include "gfx/Texture.h"

#include <glm/glm.hpp>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace sr {

//This part of the code is for the one platform to draw: a unit cube transformed by `model`.
struct PlatformDraw {
    glm::mat4 model{1.0f};
    glm::vec4 color{1.0f};
    glm::vec3 emissive{0.0f}; // light the object gives off itself (crystals, portal)
    glm::vec3 textureOrigin{0.0f}; // resting centre: the texture is pinned here, so it moves with the platform
    float surface = 0.0f;          // 0 = stone, 1 = cloud, 2 = ice (see lit.frag)
};

// A loaded model to draw, e.g. the robot, a crystal or the portal.
struct ModelInstance {
    const Model* model = nullptr;
    glm::mat4 transform{1.0f};
    glm::vec3 tint{1.0f};          // multiplies the model's own colours
    glm::vec3 extraEmissive{0.0f}; // extra glow on top of the model's own
    float glowScale = 1.0f;        // scales the model's own glow (0 = switched off)
    float saturation = 1.0f;       // 1 = the model's own colours, 0 = greyscale (e.g. a locked portal)
};

struct PointLight {
    glm::vec3 position{0.0f};
    glm::vec3 color{1.0f};
    float radius = 6.0f; // no light beyond this distance
};

// Feature switches (F3 and F4 in the game), handy for showing what each one adds.
struct RenderSettings {
    bool wireframe = false;
    bool shadows = true;
    bool landingMarker = true;
    bool frustumCulling = true;
};

// What the last frame cost, shown in the window title (F5 toggles culling to compare).
struct RenderStats {
    int drawCalls = 0;
    int platformsDrawn = 0;
    int platformsTotal = 0;
    int modelsDrawn = 0;
    int modelsTotal = 0;
};

// This part of the code is for the description of one frame. The app fills it in; the renderer only draws it
// and knows nothing about game rules.
// Something drawn as pure added light, with additive blending and no depth writes
// (Lightkeeper update): soft halos around light particles, the lamp and the player's
// carried light, and the lighthouse beams. Only the model's shape is used.
struct GlowInstance {
    const Model* model = nullptr;
    glm::mat4 transform{1.0f};
    glm::vec3 color{1.0f};   // the light added; brightest where the surface faces the camera
    bool beam = false;       // a beam also fades out along its length...
    glm::vec3 origin{0.0f};  // ...starting from here
    float length = 1.0f;     // ...reaching zero at this distance
};

struct RenderScene {
    glm::mat4 view{1.0f};
    glm::mat4 projection{1.0f};
    glm::vec3 cameraPos{0.0f};
    std::vector<PlatformDraw> platforms;
    std::vector<ModelInstance> models;
    std::vector<PointLight> lights;  // the shader uses at most 8
    glm::vec3 shadowFocus{0.0f};     // centre of the shadowed area (the player)
    glm::vec3 playerFeet{0.0f};      // for the landing marker
    float time = 0.0f;
    std::vector<GlowInstance> glows; // drawn last, added on top
    // Lightkeeper update: 0 = the dark night above the clouds, 1 = relit (warm, golden sky).
    // Sun/moon, ambient light, fog and sky colours are all blended between the two.
    float worldLight = 0.0f;
};

class Renderer {
public:
    explicit Renderer(const std::string& shaderDir);
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    void render(const RenderScene& scene, glm::ivec2 framebufferSize, const RenderSettings& settings);

    // Builds the procedural sea of clouds far below the level, centred under the path.
    // (Playtest round 1: this replaced the ground and water, so the game is set in the sky.)
    void setCloudSea(uint32_t seed, const glm::vec3& centre, float height);

    int drawCalls() const { return m_drawCalls; }
    const RenderStats& stats() const { return m_stats; }

private:
    void skyPass(const RenderScene& scene, const glm::mat4& viewProj);
    void platformPass(const RenderScene& scene, const glm::mat4& viewProj, bool wireframe);
    void cullAndUpload(const RenderScene& scene, const glm::mat4& viewProj, const RenderSettings& settings);
    void ensureInstanceCapacity(size_t count);
    void updateLightMatrix(const glm::vec3& focus);
    void shadowPass(const RenderScene& scene);
    void setFrameUniforms(const RenderScene& scene, const glm::mat4& viewProj, const RenderSettings& settings);
    void cloudSeaPass();
    void glowPass(const RenderScene& scene);
    void drawModels(const Shader& shader, const RenderScene& scene, bool depthOnly, bool cull);

    Shader m_lit;
    Shader m_sky;
    Shader m_depth;                          // shadow pass
    std::unique_ptr<Mesh> m_cube;
    std::unique_ptr<Mesh> m_cloudSea;        // Perlin-noise cloud tops, rebuilt for each level
    std::unique_ptr<Texture2D> m_stoneTex;   // generated in code
    std::unique_ptr<Texture2D> m_detailTex;
    std::unique_ptr<ShadowMap> m_shadowMap;
    glm::mat4 m_cloudSeaModel{1.0f};
    float m_cloudSeaHeight = 0.0f;
    glm::mat4 m_lightViewProj{1.0f};
    // Instancing: one buffer holding [all platforms][visible platforms]. The shadow pass
    // reads the first block, the main pass the second, so each is a single draw call.
    GLuint m_instanceBuffer = 0;
    size_t m_instanceCapacity = 0;
    std::vector<InstanceData> m_instances;  // scratch lists reused every frame,
    std::vector<char> m_modelVisible;       // so culling never allocates
    size_t m_platformCount = 0;
    size_t m_visibleCount = 0;
    RenderStats m_stats;
    bool m_shadowsOn = true; // remembered for passes after the cloud sea switches shadows off
    GLuint m_emptyVao = 0; // This part of the code is for the the sky's full-screen triangle needs a VAO but no buffers
    int m_drawCalls = 0;
};

} // This part of the code is for the namespace sr
