#include "gfx/UiRenderer.h"
#include "util/PixelFont.h"

#include <algorithm>
#include <cstddef>

namespace sr {

UiRenderer::UiRenderer(const std::string& shaderDir)
    : m_shader(Shader::fromFiles(shaderDir + "ui.vert", shaderDir + "ui.frag")) {
    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);
    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(UiVertex), reinterpret_cast<void*>(offsetof(UiVertex, pixel)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(UiVertex), reinterpret_cast<void*>(offsetof(UiVertex, color)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(UiVertex), reinterpret_cast<void*>(offsetof(UiVertex, shape)));
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(UiVertex), reinterpret_cast<void*>(offsetof(UiVertex, radius)));
    glBindVertexArray(0);
}

UiRenderer::~UiRenderer() {
    glDeleteBuffers(1, &m_vbo);
    glDeleteVertexArrays(1, &m_vao);
}

void UiRenderer::begin(glm::ivec2 screenSize) {
    m_screen = glm::vec2(screenSize);
    m_vertices.clear(); // keeps its memory, so later frames don't reallocate
}

void UiRenderer::rect(float x, float y, float w, float h, const glm::vec4& c) {
    // Two triangles per rectangle.
    const UiVertex a{{x, y}, c}, b{{x + w, y}, c}, d{{x + w, y + h}, c}, e{{x, y + h}, c};
    m_vertices.insert(m_vertices.end(), {a, b, d, a, d, e});
}

void UiRenderer::roundRect(float x, float y, float w, float h, float radius, const glm::vec4& c) {
    const glm::vec2 half(w * 0.5f, h * 0.5f);
    const float r = std::min(radius, std::min(half.x, half.y));
    const auto v = [&](float px, float py) {
        return UiVertex{{px, py}, c, glm::vec4(px - (x + half.x), py - (y + half.y), half.x, half.y), r};
    };
    const UiVertex a = v(x, y), b = v(x + w, y), d = v(x + w, y + h), e = v(x, y + h);
    m_vertices.insert(m_vertices.end(), {a, b, d, a, d, e});
}

void UiRenderer::text(const std::string& str, float x, float y, float pixel, const glm::vec4& color, Align align) {
    const float width = static_cast<float>(pixelfont::textWidth(str)) * pixel;
    if (align == Align::Centre) x -= width * 0.5f;
    if (align == Align::Right) x -= width;

    for (char ch : str) {
        if (const char* const* rows = pixelfont::glyph(ch)) {
            for (int row = 0; row < pixelfont::kGlyphHeight; ++row) {
                // Row 0 is the top of the glyph, but y grows upwards on screen.
                const float py = y + static_cast<float>(pixelfont::kGlyphHeight - 1 - row) * pixel;
                for (int col = 0; col < pixelfont::kGlyphWidth; ++col) {
                    if (rows[row][col] == '#') {
                        rect(x + static_cast<float>(col) * pixel, py, pixel, pixel, color);
                    }
                }
            }
        }
        x += static_cast<float>(pixelfont::kAdvance) * pixel;
    }
}

void UiRenderer::shadowedText(const std::string& str, float x, float y, float pixel, const glm::vec4& color, Align align) {
    const float offset = std::max(1.0f, pixel * 0.5f);
    text(str, x + offset, y - offset, pixel, glm::vec4(0.0f, 0.0f, 0.0f, color.a * 0.55f), align);
    text(str, x, y, pixel, color, align);
}

void UiRenderer::end() {
    if (m_vertices.empty()) {
        return;
    }
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    if (m_vertices.size() > m_capacity) {
        m_capacity = m_vertices.size() * 2; // grow with headroom
        glBufferData(GL_ARRAY_BUFFER, m_capacity * sizeof(UiVertex), nullptr, GL_DYNAMIC_DRAW);
    }
    glBufferSubData(GL_ARRAY_BUFFER, 0, m_vertices.size() * sizeof(UiVertex), m_vertices.data());

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    m_shader.use();
    m_shader.set("uScreenSize", m_screen);
    glBindVertexArray(m_vao);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(m_vertices.size()));
    glBindVertexArray(0);

    glDisable(GL_BLEND);
    glEnable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
}

} // namespace sr
