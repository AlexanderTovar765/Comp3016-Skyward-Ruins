#pragma once
#include <glad/glad.h>

namespace sr {

// Depth-only framebuffer rendered from the sun's point of view.
// The depth texture uses hardware depth comparison (sampler2DShadow), which
// gives bilinear-filtered PCF for free on every lookup.
class ShadowMap {
public:
    explicit ShadowMap(int size);
    ~ShadowMap();
    ShadowMap(const ShadowMap&) = delete;
    ShadowMap& operator=(const ShadowMap&) = delete;

    void beginWrite() const;  // binds the FBO and sets the viewport
    void bindTexture(GLuint unit) const;
    int size() const { return m_size; }

private:
    int m_size;
    GLuint m_fbo = 0;
    GLuint m_depth = 0;
};

} // namespace sr
