#include "core/Window.h"
#include "core/GLDebug.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <cstdio>
#include <stdexcept>

namespace sr {

namespace {

Input& inputOf(GLFWwindow* w) {
    return static_cast<Window*>(glfwGetWindowUserPointer(w))->input();
}

void onGlfwError(int code, const char* description) {
    std::fprintf(stderr, "[GLFW %d] %s\n", code, description);
}

} // This part of the code is for the namespace

Window::Window(const WindowConfig& config) {
    glfwSetErrorCallback(onGlfwError);
    if (!glfwInit()) {
        throw std::runtime_error("Failed to initialise GLFW");
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
    glfwWindowHint(GLFW_SAMPLES, config.msaaSamples);
    glfwWindowHint(GLFW_VISIBLE, config.visible ? GLFW_TRUE : GLFW_FALSE);
#ifndef NDEBUG
    glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GLFW_TRUE);
#endif

    GLFWmonitor* monitor = config.fullscreen ? glfwGetPrimaryMonitor() : nullptr;
    int width = config.width;
    int height = config.height;
    if (monitor) {
        const GLFWvidmode* mode = glfwGetVideoMode(monitor);
        width = mode->width;
        height = mode->height;
    }

    m_window = glfwCreateWindow(width, height, config.title.c_str(), monitor, nullptr);
    if (!m_window) {
        glfwTerminate();
        throw std::runtime_error("Failed to create an OpenGL 4.5 window (is your GPU driver up to date?)");
    }
    glfwMakeContextCurrent(m_window);
    glfwSwapInterval(config.vsync ? 1 : 0);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        glfwDestroyWindow(m_window);
        glfwTerminate();
        throw std::runtime_error("Failed to load OpenGL functions with GLAD");
    }
    std::printf("OpenGL %s | %s\n", glGetString(GL_VERSION), glGetString(GL_RENDERER));
    enableGLDebugOutput();

    glfwSetWindowUserPointer(m_window, this);
    glfwSetKeyCallback(m_window, [](GLFWwindow* w, int key, int, int action, int) {
        inputOf(w).onKey(key, action);
    });
    glfwSetCursorPosCallback(m_window, [](GLFWwindow* w, double x, double y) {
        inputOf(w).onMouseMove(x, y);
    });
    glfwSetScrollCallback(m_window, [](GLFWwindow* w, double, double y) {
        inputOf(w).onScroll(y);
    });
}

Window::~Window() {
    if (m_window) {
        glfwDestroyWindow(m_window);
    }
    glfwTerminate();
}

bool Window::shouldClose() const { return glfwWindowShouldClose(m_window); }
void Window::requestClose() { glfwSetWindowShouldClose(m_window, GLFW_TRUE); }
void Window::pollEvents() {
    glfwPollEvents();
    m_input.pollGamepad();
}
void Window::swapBuffers() { glfwSwapBuffers(m_window); }
void Window::setTitle(const std::string& title) { glfwSetWindowTitle(m_window, title.c_str()); }
double Window::time() const { return glfwGetTime(); }
bool Window::isFocused() const { return glfwGetWindowAttrib(m_window, GLFW_FOCUSED) == GLFW_TRUE; }

glm::ivec2 Window::framebufferSize() const {
    int w = 0, h = 0;
    glfwGetFramebufferSize(m_window, &w, &h);
    return {w, h};
}

float Window::aspect() const {
    const glm::ivec2 s = framebufferSize();
    return s.y > 0 ? static_cast<float>(s.x) / static_cast<float>(s.y) : 1.0f;
}

void Window::setMouseCaptured(bool captured) {
    m_mouseCaptured = captured;
    glfwSetInputMode(m_window, GLFW_CURSOR, captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    if (captured && glfwRawMouseMotionSupported()) {
        glfwSetInputMode(m_window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
    }
    m_input.resetMouse();
}

} // This part of the code is for the namespace sr
