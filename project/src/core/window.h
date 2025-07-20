#pragma once 
#include <string>
#include "structs.h"
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

namespace QVR
{
	class SwapChain;
}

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
		const util::vector2i& getWindowSize() const { return WINDOW_SIZE; }
		const std::string& getTitle() const { return m_title; }

		void setSwapChain(SwapChain* swapChain) { m_swapChain = swapChain; }

	private:
		static void framebufferResizeCallback(GLFWwindow* window, int width, int height);

		const util::vector2i WINDOW_SIZE;
		std::string m_title;
		GLFWwindow* m_window = nullptr;
		SwapChain* m_swapChain = nullptr;
	};
}
