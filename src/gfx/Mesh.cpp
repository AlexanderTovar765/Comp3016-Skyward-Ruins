#include "gfx/Mesh.h"

#include <cstddef>
#include <utility>

namespace sr {

Mesh::Mesh(const MeshData& data) : m_indexCount(static_cast<GLsizei>(data.indices.size())) {
    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);
    glGenBuffers(1, &m_ebo);

    glBindVertexArray(m_vao);

    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, data.vertices.size() * sizeof(Vertex), data.vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, data.indices.size() * sizeof(uint32_t), data.indices.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, normal)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, uv)));

    glBindVertexArray(0);
}

Mesh::~Mesh() { release(); }

void Mesh::release() {
    if (m_vao) {
        glDeleteVertexArrays(1, &m_vao);
        glDeleteBuffers(1, &m_vbo);
        glDeleteBuffers(1, &m_ebo);
    }
    m_vao = m_vbo = m_ebo = 0;
}

Mesh::Mesh(Mesh&& o) noexcept
    : m_vao(std::exchange(o.m_vao, 0)), m_vbo(std::exchange(o.m_vbo, 0)),
      m_ebo(std::exchange(o.m_ebo, 0)), m_indexCount(o.m_indexCount) {}

Mesh& Mesh::operator=(Mesh&& o) noexcept {
    if (this != &o) {
        release();
        m_vao = std::exchange(o.m_vao, 0);
        m_vbo = std::exchange(o.m_vbo, 0);
        m_ebo = std::exchange(o.m_ebo, 0);
        m_indexCount = o.m_indexCount;
    }
    return *this;
}

void Mesh::draw() const {
    glBindVertexArray(m_vao);
    glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr);
}

void Mesh::drawInstanced(GLsizei instanceCount, GLuint baseInstance) const {
    glBindVertexArray(m_vao);
    glDrawElementsInstancedBaseInstance(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr, instanceCount, baseInstance);
}

void Mesh::attachInstanceBuffer(GLuint instanceBuffer) const {
    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, instanceBuffer);
    // A mat4 attribute occupies four consecutive vec4 locations.
    for (GLuint col = 0; col < 4; ++col) {
        const GLuint loc = 3 + col;
        glEnableVertexAttribArray(loc);
        glVertexAttribPointer(loc, 4, GL_FLOAT, GL_FALSE, sizeof(InstanceData),
                              reinterpret_cast<void*>(offsetof(InstanceData, model) + sizeof(glm::vec4) * col));
        glVertexAttribDivisor(loc, 1);
    }
    glEnableVertexAttribArray(7);
    glVertexAttribPointer(7, 4, GL_FLOAT, GL_FALSE, sizeof(InstanceData), reinterpret_cast<void*>(offsetof(InstanceData, color)));
    glVertexAttribDivisor(7, 1);
    glEnableVertexAttribArray(8);
    glVertexAttribPointer(8, 4, GL_FLOAT, GL_FALSE, sizeof(InstanceData), reinterpret_cast<void*>(offsetof(InstanceData, extra)));
    glVertexAttribDivisor(8, 1);
    glBindVertexArray(0);
}

} // This part of the code is for the namespace sr
