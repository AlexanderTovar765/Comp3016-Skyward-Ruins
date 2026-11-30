#pragma once
#include "gfx/Mesh.h"
#include "gfx/Shader.h"

#include <glm/glm.hpp>
#include <memory>
#include <string>
#include <vector>

namespace sr {

//This part of the code is for the one platform to draw: a unit cube transformed by `model`.
struct PlatformDraw {
    glm::mat4 model{1.0f};
    glm::vec4 color{1.0f};
    glm::vec3 emissive{0.0f}; // light the object gives off itself (crystals, portal)
};

// This part of the code is for the description of one frame. The app fills it in; the renderer only draws it
// and knows nothing about game rules.
struct RenderScene {
    glm::mat4 view{1.0f};
    glm::mat4 projection{1.0f};
    glm::vec3 cameraPos{0.0f};
    std::vector<PlatformDraw> platforms;
    float time = 0.0f;
};

class Renderer {
public:
    explicit Renderer(const std::string& shaderDir);
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    void render(const RenderScene& scene, glm::ivec2 framebufferSize, bool wireframe);

    int drawCalls() const { return m_drawCalls; }

private:
    void skyPass(const RenderScene& scene, const glm::mat4& viewProj);
    void platformPass(const RenderScene& scene, const glm::mat4& viewProj, bool wireframe);

    Shader m_lit;
    Shader m_sky;
    std::unique_ptr<Mesh> m_cube;
    GLuint m_emptyVao = 0; // This part of the code is for the the sky's full-screen triangle needs a VAO but no buffers
    int m_drawCalls = 0;
};

} // This part of the code is for the namespace sr
