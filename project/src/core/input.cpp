
#include "input.h"
#include <algorithm>
#include <cstring>

namespace QVR
{
    // Static storage
    GLFWwindow* Input::m_window = nullptr;
    std::array<unsigned char, GLFW_KEY_LAST + 1> Input::m_currKeys{};
    std::array<unsigned char, GLFW_KEY_LAST + 1> Input::m_prevKeys{};

    std::array<unsigned char, GLFW_MOUSE_BUTTON_LAST + 1> Input::m_currMouse{};
    std::array<unsigned char, GLFW_MOUSE_BUTTON_LAST + 1> Input::m_prevMouse{};

    glm::vec2 Input::m_mousePos{0.0f, 0.0f};
    glm::vec2 Input::m_prevMousePos{0.0f, 0.0f};
    glm::vec2 Input::m_mouseDelta{0.0f, 0.0f};
    glm::vec2 Input::m_scrollDelta{0.0f, 0.0f};

    bool Input::m_cursorLocked = false;
    bool Input::m_initialized = false;

    static void setCursorMode(GLFWwindow* window, bool locked)
    {
        if (!window) return;
        glfwSetInputMode(window, GLFW_CURSOR, locked ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    }

    void Input::initialize(GLFWwindow* window)
    {
        if (m_initialized) return;
        m_initialized = true;
        m_window = window;

        m_currKeys.fill(0);
        m_prevKeys.fill(0);
        m_currMouse.fill(0);
        m_prevMouse.fill(0);
        m_mousePos = m_prevMousePos = m_mouseDelta = m_scrollDelta = glm::vec2(0.0f);

        // Install callbacks
        glfwSetKeyCallback(m_window, keyCallback);
        glfwSetMouseButtonCallback(m_window, mouseButtonCallback);
        glfwSetCursorPosCallback(m_window, cursorPosCallback);
        glfwSetScrollCallback(m_window, scrollCallback);
        glfwSetWindowFocusCallback(m_window, windowFocusCallback);

        // Initialize mouse pos
        double x, y;
        glfwGetCursorPos(m_window, &x, &y);
        m_mousePos = m_prevMousePos = glm::vec2((float)x, (float)y);
    }

    void Input::shutdown()
    {
        if (!m_initialized) return;
        // Clear callbacks we set
        if (m_window)
        {
            glfwSetKeyCallback(m_window, nullptr);
            glfwSetMouseButtonCallback(m_window, nullptr);
            glfwSetCursorPosCallback(m_window, nullptr);
            glfwSetScrollCallback(m_window, nullptr);
            glfwSetWindowFocusCallback(m_window, nullptr);
        }
        m_window = nullptr;
        m_initialized = false;
    }

    void Input::poll()
    {
        m_prevKeys = m_currKeys;
        m_prevMouse = m_currMouse;
        m_prevMousePos = m_mousePos;
        m_mouseDelta = glm::vec2(0.0f);    
        m_scrollDelta = glm::vec2(0.0f);  
    }

    bool Input::isKeyDown(int key)
    {
        if (key < 0 || key > GLFW_KEY_LAST) return false;
        return m_currKeys[(size_t)key] != 0;
    }

    bool Input::wasKeyPressed(int key)
    {
        if (key < 0 || key > GLFW_KEY_LAST) return false;
        return m_currKeys[(size_t)key] != 0 && m_prevKeys[(size_t)key] == 0;
    }

    bool Input::wasKeyReleased(int key)
    {
        if (key < 0 || key > GLFW_KEY_LAST) return false;
        return m_currKeys[(size_t)key] == 0 && m_prevKeys[(size_t)key] != 0;
    }

    bool Input::isMouseButtonDown(int button)
    {
        if (button < 0 || button > GLFW_MOUSE_BUTTON_LAST) return false;
        return m_currMouse[(size_t)button] != 0;
    }

    bool Input::wasMouseButtonPressed(int button)
    {
        if (button < 0 || button > GLFW_MOUSE_BUTTON_LAST) return false;
        return m_currMouse[(size_t)button] != 0 && m_prevMouse[(size_t)button] == 0;
    }

    bool Input::wasMouseButtonReleased(int button)
    {
        if (button < 0 || button > GLFW_MOUSE_BUTTON_LAST) return false;
        return m_currMouse[(size_t)button] == 0 && m_prevMouse[(size_t)button] != 0;
    }

    glm::vec2 Input::getMousePosition()
    {
        return m_mousePos;
    }

    glm::vec2 Input::getMouseDelta()
    {
        return m_mouseDelta;
    }

    glm::vec2 Input::getScrollDelta()
    {
        return m_scrollDelta;
    }

    void Input::setCursorLocked(bool locked)
    {
        m_cursorLocked = locked;
        setCursorMode(m_window, locked);
    }

    bool Input::isCursorLocked()
    {
        return m_cursorLocked;
    }

    // Callbacks
    void Input::keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
    {
        if (key < 0 || key > GLFW_KEY_LAST) return;
        if (action == GLFW_PRESS) m_currKeys[(size_t)key] = 1;
        else if (action == GLFW_RELEASE) m_currKeys[(size_t)key] = 0;
    }

    void Input::mouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
    {
        if (button < 0 || button > GLFW_MOUSE_BUTTON_LAST) return;
        if (action == GLFW_PRESS) m_currMouse[(size_t)button] = 1;
        else if (action == GLFW_RELEASE) m_currMouse[(size_t)button] = 0;
    }

    void Input::cursorPosCallback(GLFWwindow* window, double xpos, double ypos)
    {
        glm::vec2 newPos{ (float)xpos, (float)ypos };
        m_mouseDelta += (newPos - m_mousePos);
        m_mousePos = newPos;
    }

    void Input::scrollCallback(GLFWwindow* window, double xoffset, double yoffset)
    {
        m_scrollDelta += glm::vec2((float)xoffset, (float)yoffset);
    }

    void Input::windowFocusCallback(GLFWwindow* window, int focused)
    {
        if (!focused)
        {
            m_currKeys.fill(0);
            m_currMouse.fill(0);
        }
    }
}
