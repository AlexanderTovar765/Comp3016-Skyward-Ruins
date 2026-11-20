#include "core/Input.h"

#include <GLFW/glfw3.h>

#include <cmath>

namespace sr {

namespace {
float deadzone(float v) {
    constexpr float kDead = 0.18f;
    if (std::abs(v) < kDead) {
        return 0.0f;
    }
    return (v - std::copysign(kDead, v)) / (1.0f - kDead);
}
} // This part of the code is for the namespace

bool Input::isDown(int key) const {
    return key >= 0 && key < kMaxKeys && m_down[key];
}

bool Input::wasPressed(int key) const {
    return key >= 0 && key < kMaxKeys && m_pressed[key];
}

void Input::onKey(int key, int action) {
    if (key < 0 || key >= kMaxKeys) {
        return;
    }
    if (action == GLFW_PRESS) {
        m_down[key] = true;
        m_pressed[key] = true;
    } else if (action == GLFW_RELEASE) {
        m_down[key] = false;
    }
}

void Input::onMouseMove(double x, double y) {
    if (m_firstMouse) {
        m_lastMouse = {x, y};
        m_firstMouse = false;
        return;
    }
    m_mouseDelta += glm::vec2(static_cast<float>(x - m_lastMouse.x), static_cast<float>(y - m_lastMouse.y));
    m_lastMouse = {x, y};
}

void Input::onScroll(double yOffset) {
    m_scrollDelta += static_cast<float>(yOffset);
}

void Input::pollGamepad() {
    GLFWgamepadstate state;
    m_gamepad = Gamepad{};
    if (!glfwJoystickIsGamepad(GLFW_JOYSTICK_1) || !glfwGetGamepadState(GLFW_JOYSTICK_1, &state)) {
        m_prevPadJump = m_prevPadStart = false;
        return;
    }
    m_gamepad.connected = true;
    m_gamepad.leftStick = {deadzone(state.axes[GLFW_GAMEPAD_AXIS_LEFT_X]), deadzone(state.axes[GLFW_GAMEPAD_AXIS_LEFT_Y])};
    m_gamepad.rightStick = {deadzone(state.axes[GLFW_GAMEPAD_AXIS_RIGHT_X]), deadzone(state.axes[GLFW_GAMEPAD_AXIS_RIGHT_Y])};
    m_gamepad.jumpDown = state.buttons[GLFW_GAMEPAD_BUTTON_A] == GLFW_PRESS;
    const bool start = state.buttons[GLFW_GAMEPAD_BUTTON_START] == GLFW_PRESS;
    m_gamepad.jumpPressed = m_gamepad.jumpDown && !m_prevPadJump;
    m_gamepad.startPressed = start && !m_prevPadStart;
    m_prevPadJump = m_gamepad.jumpDown;
    m_prevPadStart = start;
}

void Input::endFrame() {
    m_pressed.fill(false);
    m_mouseDelta = glm::vec2(0.0f);
    m_scrollDelta = 0.0f;
}

} // This part of the code is for the namespace sr
