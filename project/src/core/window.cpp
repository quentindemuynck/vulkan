#include "window.h"

#include "swapChain.h"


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
		 glfwSetWindowUserPointer(m_window, this);
		 glfwSetFramebufferSizeCallback(m_window, framebufferResizeCallback);
	}

	 Window::~Window()
	 {
		 if (m_window)
		 {
			 glfwDestroyWindow(m_window);
			 m_window = nullptr;
		 }
	 }

	 void Window::framebufferResizeCallback(GLFWwindow* window, int width, int height)
	 {
		 Window* appWindow = reinterpret_cast<Window*>(glfwGetWindowUserPointer(window));
		 if (appWindow)
		 {
			 appWindow->m_swapChain->setFrameBuffersResized(true);
		 }
		 else
		 {
			 std::cerr << "Error: Window pointer is null in framebuffer resize callback." << std::endl;
		 }
	 }
}
