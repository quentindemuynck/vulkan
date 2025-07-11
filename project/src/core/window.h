#pragma once 
#include <string>
#include "structs.h"
#define GLFW_INCLUDE_VULKAN
#include "GLFW/glfw3.h"


namespace QVR
{
	class Window final
	{
	public:
		Window(std::string title, const util::vector2i windowSize, bool resizable = true);
		~Window();

		Window(const Window&) = delete;
		Window& operator=(const Window&) = delete;
		Window(Window&&) = delete;
		Window& operator=(Window&&) = delete;

		GLFWwindow* getWindow() const { return m_window; }

	private:
		const util::vector2i WINDOW_SIZE;
		std::string m_title;
		GLFWwindow* m_window = nullptr;
	};
}
