#pragma once
#include "game/Primitives.h"

#include <glad/glad.h>
#include <glm/glm.hpp>

namespace sr {

// Per-instance data for instanced drawing (one entry per platform).
struct InstanceData {
    glm::mat4 model;
    glm::vec4 color;
    // xyz: the platform's resting centre, so its texture stays fixed to it while it moves
    // (playtest round 1: the texture used to slide across moving platforms).
    // w: surface look (0 = stone, 1 = cloud, 2 = ice).
    glm::vec4 extra;
};

// This part of the code is for the GPU copy of a MeshData: owns a VAO + vertex buffer + index buffer.
// This part of the code is for the vertex layout: location 0 = position, 1 = normal, 2 = uv.
class Mesh {
public:
    explicit Mesh(const MeshData& data);
    ~Mesh();
    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;

    void draw() const;

    // Draws `instanceCount` copies in one call. baseInstance offsets where
    // per-instance data is read from in the instance buffer.
    void drawInstanced(GLsizei instanceCount, GLuint baseInstance = 0) const;

    // Binds `instanceBuffer` (an array of InstanceData) to attribute locations
    // 3-6 (mat4 model), 7 (vec4 colour) and 8 (vec4 extra), advancing once per instance.
    void attachInstanceBuffer(GLuint instanceBuffer) const;

    GLsizei indexCount() const { return m_indexCount; }

private:
    void release();

    GLuint m_vao = 0;
    GLuint m_vbo = 0;
    GLuint m_ebo = 0;
    GLsizei m_indexCount = 0;
};

} // This part of the code is for the namespace sr
