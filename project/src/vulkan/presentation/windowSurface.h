#pragma once

#include <vulkan/vulkan.h>

#include <GLFW/glfw3.h>
#include "structs.h"

namespace QVR
{
	class WindowSurface final
	{
	public:
		WindowSurface(util::DeletionQueue& queue, VkInstance instance, GLFWwindow* window);
		~WindowSurface();
		WindowSurface(const WindowSurface&) = delete;
		WindowSurface& operator=(const WindowSurface&) = delete;
		WindowSurface(WindowSurface&&) = delete;
		WindowSurface& operator=(WindowSurface&&) = delete;
		VkSurfaceKHR getSurface() const { return m_surface; }
	private:
		void createSurface();

		util::DeletionQueue& m_deletionQueue;
		VkInstance m_instance{ VK_NULL_HANDLE };
		GLFWwindow* m_window{ nullptr };
		VkSurfaceKHR m_surface{ VK_NULL_HANDLE };
	};
}	