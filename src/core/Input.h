#pragma once
#include <glm/glm.hpp>

#include <array>

struct GLFWwindow;

namespace sr {

// This part of the code collects keyboard, mouse and gamepad state each frame. Window feeds it from
// GLFW callbacks; game code only ever asks questions ("is W down?").
class Input {
public:
    struct Gamepad {
        bool connected = false;
        glm::vec2 leftStick{0.0f};
        glm::vec2 rightStick{0.0f};
        bool jumpDown = false;
        bool jumpPressed = false;
        bool startPressed = false;
    };

    bool isDown(int key) const;
    bool wasPressed(int key) const; // This part of the code is for went down this frame
    glm::vec2 mouseDelta() const { return m_mouseDelta; }
    float scrollDelta() const { return m_scrollDelta; }
    const Gamepad& gamepad() const { return m_gamepad; }

    // This part of the code is for the frame lifecycle
    void pollGamepad();
    void endFrame();
    void resetMouse() { m_firstMouse = true; }

    // This part of the code is for the event sinks (called by Window)
    void onKey(int key, int action);
    void onMouseMove(double x, double y);
    void onScroll(double yOffset);

private:
    static constexpr int kMaxKeys = 512;
    std::array<bool, kMaxKeys> m_down{};
    std::array<bool, kMaxKeys> m_pressed{};
    glm::vec2 m_mouseDelta{0.0f};
    glm::dvec2 m_lastMouse{0.0};
    bool m_firstMouse = true;
    float m_scrollDelta = 0.0f;
    Gamepad m_gamepad;
    bool m_prevPadJump = false;
    bool m_prevPadStart = false;
};

} // This part of the code is for the namespace sr
