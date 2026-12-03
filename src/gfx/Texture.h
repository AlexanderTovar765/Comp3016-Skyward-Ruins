#pragma once
#include "util/ProceduralTextures.h"

#include <glad/glad.h>

namespace sr {

// RAII 2D texture uploaded from a CPU image, with mipmaps and repeat wrapping.
class Texture2D {
public:
    explicit Texture2D(const ImageRGBA& image);
    ~Texture2D();
    Texture2D(const Texture2D&) = delete;
    Texture2D& operator=(const Texture2D&) = delete;

    void bind(GLuint unit) const;

private:
    GLuint m_id = 0;
};

} // namespace sr
