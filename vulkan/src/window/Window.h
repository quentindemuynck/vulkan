#pragma once

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <string>

namespace QVR {

	class Window {
	public:
		Window(uint32_t width, uint32_t height, const std::string& title);
		~Window();

		// non-copyable, movable
		Window(const Window&) = delete;
		Window& operator=(const Window&) = delete;
		Window(Window&&) noexcept;
		Window& operator=(Window&&) noexcept;

		GLFWwindow* get() const noexcept { return m_Window; }
		bool shouldClose() const noexcept { return glfwWindowShouldClose(m_Window); }
		void pollEvents() const noexcept { glfwPollEvents(); }

	private:
		GLFWwindow* m_Window = nullptr;
		uint32_t     m_Width;
		uint32_t     m_Height;
	};

}  // namespace QVR
