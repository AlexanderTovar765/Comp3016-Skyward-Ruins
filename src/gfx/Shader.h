#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>

#include <string>
#include <unordered_map>

namespace sr {

// This part of the code is for a linked GLSL program built from external vertex + fragment shader files.
// This part of the code is for the uniform locations are cached so glGetUniformLocation runs once per name.
class Shader {
public:
    static Shader fromFiles(const std::string& vertexPath, const std::string& fragmentPath);

    Shader() = default;
    ~Shader();
    Shader(Shader&& other) noexcept;
    Shader& operator=(Shader&& other) noexcept;
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    void use() const;
    GLuint id() const { return m_program; }

    void set(const std::string& name, int value) const;
    void set(const std::string& name, bool value) const;
    void set(const std::string& name, float value) const;
    void set(const std::string& name, const glm::vec2& value) const;
    void set(const std::string& name, const glm::vec3& value) const;
    void set(const std::string& name, const glm::vec4& value) const;
    void set(const std::string& name, const glm::mat4& value) const;

private:
    explicit Shader(GLuint program) : m_program(program) {}
    GLint location(const std::string& name) const;

    GLuint m_program = 0;
    mutable std::unordered_map<std::string, GLint> m_locations;
};

} // This part of the code is for the namespace sr
