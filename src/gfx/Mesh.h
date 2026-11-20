#pragma once
#include "game/Primitives.h"

#include <glad/glad.h>
#include <glm/glm.hpp>

namespace sr {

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

    GLsizei indexCount() const { return m_indexCount; }

private:
    void release();

    GLuint m_vao = 0;
    GLuint m_vbo = 0;
    GLuint m_ebo = 0;
    GLsizei m_indexCount = 0;
};

} // This part of the code is for the namespace sr
