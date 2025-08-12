#pragma once 
#include <string>
#include "structs.h"
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>

#include "camera.h"

namespace QVR
{
	class SwapChain;
}

namespace QVR
{
	class Window final
	{
	public:
		Window(std::string title, const glm::ivec2 windowSize,Camera* cam,bool resizable = true);
		~Window();

		Window(const Window&) = delete;
		Window& operator=(const Window&) = delete;
		Window(Window&&) = delete;
		Window& operator=(Window&&) = delete;

		GLFWwindow* getWindow() const { return m_window; }
		const glm::ivec2& getWindowSize() const { return WINDOW_SIZE; }
		const std::string& getTitle() const { return m_title; }

		void setSwapChain(SwapChain* swapChain) { m_swapChain = swapChain; }

	private:
		static void framebufferResizeCallback(GLFWwindow* window, int width, int height);

		const glm::ivec2 WINDOW_SIZE;
		std::string m_title;
		GLFWwindow* m_window = nullptr;
		SwapChain* m_swapChain = nullptr;
		Camera* m_camera{ nullptr };
	};
}
