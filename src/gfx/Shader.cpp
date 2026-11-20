#include "gfx/Shader.h"

#include <glm/gtc/type_ptr.hpp>

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace sr {

namespace {

std::string readFile(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Cannot open shader file: " + path);
    }
    std::stringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

GLuint compile(GLenum type, const std::string& source, const std::string& path) {
    const GLuint shader = glCreateShader(type);
    const char* src = source.c_str();
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        glDeleteShader(shader);
        throw std::runtime_error("Shader compile error in " + path + ":\n" + log);
    }
    return shader;
}

} // This part of the code is for the namespace

Shader Shader::fromFiles(const std::string& vertexPath, const std::string& fragmentPath) {
    const GLuint vs = compile(GL_VERTEX_SHADER, readFile(vertexPath), vertexPath);
    const GLuint fs = compile(GL_FRAGMENT_SHADER, readFile(fragmentPath), fragmentPath);

    const GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glDeleteShader(vs); // This part of the code is for the program keeps what it needs
    glDeleteShader(fs);

    GLint ok = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        glDeleteProgram(program);
        throw std::runtime_error("Shader link error (" + vertexPath + " + " + fragmentPath + "):\n" + log);
    }
    return Shader(program);
}

Shader::~Shader() {
    if (m_program) {
        glDeleteProgram(m_program);
    }
}

Shader::Shader(Shader&& other) noexcept
    : m_program(std::exchange(other.m_program, 0)), m_locations(std::move(other.m_locations)) {}

Shader& Shader::operator=(Shader&& other) noexcept {
    if (this != &other) {
        if (m_program) {
            glDeleteProgram(m_program);
        }
        m_program = std::exchange(other.m_program, 0);
        m_locations = std::move(other.m_locations);
    }
    return *this;
}

void Shader::use() const { glUseProgram(m_program); }

GLint Shader::location(const std::string& name) const {
    const auto it = m_locations.find(name);
    if (it != m_locations.end()) {
        return it->second;
    }
    const GLint loc = glGetUniformLocation(m_program, name.c_str());
    m_locations.emplace(name, loc); // This part of the code is so the -1 is cached too: unused uniforms are silently ignored
    return loc;
}

void Shader::set(const std::string& n, int v) const { glUniform1i(location(n), v); }
void Shader::set(const std::string& n, bool v) const { glUniform1i(location(n), v ? 1 : 0); }
void Shader::set(const std::string& n, float v) const { glUniform1f(location(n), v); }
void Shader::set(const std::string& n, const glm::vec2& v) const { glUniform2fv(location(n), 1, glm::value_ptr(v)); }
void Shader::set(const std::string& n, const glm::vec3& v) const { glUniform3fv(location(n), 1, glm::value_ptr(v)); }
void Shader::set(const std::string& n, const glm::vec4& v) const { glUniform4fv(location(n), 1, glm::value_ptr(v)); }
void Shader::set(const std::string& n, const glm::mat4& v) const {
    glUniformMatrix4fv(location(n), 1, GL_FALSE, glm::value_ptr(v));
}

} //This part of the code is for the namespace sr
