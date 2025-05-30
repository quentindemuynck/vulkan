#include "Window.h"
#include <stdexcept>

namespace QVR {

    Window::Window(uint32_t width, uint32_t height, const std::string& title)
        : m_Width(width), m_Height(height)
    {
        if (!glfwInit())
            throw std::runtime_error("Failed to initialize GLFW");

        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
        glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

        m_Window = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
        if (!m_Window) {
            glfwTerminate();
            throw std::runtime_error("Failed to create GLFW window");
        }
    }

    Window::~Window() {
        if (m_Window) {
            glfwDestroyWindow(m_Window);
        }
        glfwTerminate();
    }

    // Move constructor
    Window::Window(Window&& other) noexcept
        : m_Window(other.m_Window),
        m_Width(other.m_Width),
        m_Height(other.m_Height)
    {
        other.m_Window = nullptr;
    }

    // Move assignment
    Window& Window::operator=(Window&& other) noexcept {
        if (this != &other) {
            if (m_Window) glfwDestroyWindow(m_Window);
            m_Window = other.m_Window;
            m_Width = other.m_Width;
            m_Height = other.m_Height;
            other.m_Window = nullptr;
        }
        return *this;
    }

}  // namespace QVR
