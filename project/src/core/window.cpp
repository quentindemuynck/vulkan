#include "window.h"


namespace QVR
{
	 Window::Window(std::string title, const util::vector2i windowSize, bool resizable):
		 m_title(title), WINDOW_SIZE(windowSize)
	{
		 glfwInit();

		 int resize = resizable ? GLFW_TRUE : GLFW_FALSE;

		 glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
		 glfwWindowHint(GLFW_RESIZABLE, resize); // Resizable
		 m_window = glfwCreateWindow(WINDOW_SIZE.x, WINDOW_SIZE.y, m_title.c_str(), nullptr, nullptr);
	}

	 Window::~Window()
	 {
		 if (m_window)
		 {
			 glfwDestroyWindow(m_window);
			 m_window = nullptr;
		 }
	 }
}
