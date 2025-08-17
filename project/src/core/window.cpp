#include "window.h"

#include "swapChain.h"


namespace QVR
{
	 Window::Window(std::string title, const glm::ivec2 windowSize, Camera* cam, bool resizable):
		 m_title(title), WINDOW_SIZE(windowSize), m_camera(cam)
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

			if (!(width == 0 || height == 0)) // otherwise / 0
			{
				appWindow->m_camera->setAspectRatio(static_cast<float>(width) / static_cast<float>(height)); 

			}
		 }
		 else
		 {
			 std::cerr << "Error: Window pointer is null in framebuffer resize callback." << std::endl;
		 }
	 }
}
