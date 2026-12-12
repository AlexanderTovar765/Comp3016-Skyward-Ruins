#pragma once
#include "gfx/Shader.h"

#include <glm/glm.hpp>
#include <string>
#include <vector>

namespace sr {

// Draws 2D rectangles and pixel-font text on top of the 3D scene.
// Everything requested during a frame is collected into one vertex list and
// drawn with a single draw call in end(), however much text there is.
// Coordinates are in pixels with the origin at the bottom-left of the window.
class UiRenderer {
public:
    enum class Align { Left, Centre, Right };

    explicit UiRenderer(const std::string& shaderDir);
    ~UiRenderer();
    UiRenderer(const UiRenderer&) = delete;
    UiRenderer& operator=(const UiRenderer&) = delete;

    void begin(glm::ivec2 screenSize);
    void rect(float x, float y, float w, float h, const glm::vec4& color);
    // A rectangle with rounded corners (cosy pass). A radius of half the height (or width)
    // gives a pill or a circle. Still part of the same single draw call: each corner is
    // rounded in the fragment shader from the vertex's position inside the rectangle.
    void roundRect(float x, float y, float w, float h, float radius, const glm::vec4& color);

    // `y` is the bottom of the text; `pixel` is the size of one font pixel on screen.
    void text(const std::string& str, float x, float y, float pixel, const glm::vec4& color,
              Align align = Align::Left);

    // Same as text(), with a dark copy offset behind it so it reads on any background.
    void shadowedText(const std::string& str, float x, float y, float pixel, const glm::vec4& color,
                      Align align = Align::Left);

    void end(); // uploads and draws everything collected since begin()

    glm::vec2 screenSize() const { return m_screen; }

private:
    struct UiVertex {
        glm::vec2 pixel;
        glm::vec4 color;
        glm::vec4 shape{0.0f}; // xy: position relative to the rectangle's centre; zw: half its size
        float radius = 0.0f;   // corner radius in pixels (0 = sharp corners)
    };

    Shader m_shader;
    GLuint m_vao = 0;
    GLuint m_vbo = 0;
    size_t m_capacity = 0; // vertices the GPU buffer can hold
    std::vector<UiVertex> m_vertices;
    glm::vec2 m_screen{1.0f};
};

} // namespace sr
