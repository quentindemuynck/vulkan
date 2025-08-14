
#pragma once
#include <array>
#include <glm/glm.hpp>
#include <GLFW/glfw3.h>

namespace QVR
{
    class Input
    {
    public:
        static void initialize(GLFWwindow* window);
        static void shutdown();

        static void poll();

        //Keys
        static bool isKeyDown(int key);
        static bool wasKeyPressed(int key);
        static bool wasKeyReleased(int key); 

        //Mouse
        static bool isMouseButtonDown(int button);
        static bool wasMouseButtonPressed(int button);
        static bool wasMouseButtonReleased(int button);

        // Mouse position
        static glm::vec2 getMousePosition();  
        static glm::vec2 getMouseDelta();     
        static glm::vec2 getScrollDelta();    

        // Cursor control
        static void setCursorLocked(bool locked);
        static bool isCursorLocked();

    private:
        // GLFW callbacks
        static void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
        static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
        static void cursorPosCallback(GLFWwindow* window, double xpos, double ypos);
        static void scrollCallback(GLFWwindow* window, double xoffset, double yoffset);
        static void windowFocusCallback(GLFWwindow* window, int focused);

        // Data
        static GLFWwindow* m_window;

        static std::array<unsigned char, GLFW_KEY_LAST + 1> m_currKeys;
        static std::array<unsigned char, GLFW_KEY_LAST + 1> m_prevKeys;

        static std::array<unsigned char, GLFW_MOUSE_BUTTON_LAST + 1> m_currMouse;
        static std::array<unsigned char, GLFW_MOUSE_BUTTON_LAST + 1> m_prevMouse;

        static glm::vec2 m_mousePos;
        static glm::vec2 m_prevMousePos;
        static glm::vec2 m_mouseDelta;
        static glm::vec2 m_scrollDelta;

        static bool m_cursorLocked;
        static bool m_initialized;
    };
} 
