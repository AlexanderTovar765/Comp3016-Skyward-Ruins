#pragma once
#include "core/Input.h"

#include <glm/glm.hpp>
#include <string>

struct GLFWwindow;

namespace sr {

struct WindowConfig {
    int width = 1280;
    int height = 720;
    std::string title = "Skyward Ruins";
    bool vsync = true;
    bool fullscreen = false;
    bool visible = true;
    int msaaSamples = 4;
};

// This part of the code is for the RAII wrapper around a GLFW window + OpenGL 4.5 core context.
// Creating it also loads the OpenGL functions with GLAD.
class Window {
public:
    explicit Window(const WindowConfig& config);
    ~Window();
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    bool shouldClose() const;
    void requestClose();
    void pollEvents();
    void swapBuffers();
    void setTitle(const std::string& title);

    glm::ivec2 framebufferSize() const;
    float aspect() const;
    double time() const;

    void setMouseCaptured(bool captured);
    bool mouseCaptured() const { return m_mouseCaptured; }
    bool isFocused() const;

    Input& input() { return m_input; }

private:
    GLFWwindow* m_window = nullptr;
    Input m_input;
    bool m_mouseCaptured = false;
};

} // This part of the code is for the namespace sr
