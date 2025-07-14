#include "windowSurface.h"

#include <iostream>


namespace QVR
{
	WindowSurface::WindowSurface(util::DeletionQueue& queue, VkInstance instance, GLFWwindow* window)
		: m_deletionQueue(queue), m_instance(instance), m_window(window)
		, m_surface(VK_NULL_HANDLE)
	{
		createSurface();
		m_deletionQueue.push([=]() 
			{
			if (m_surface != VK_NULL_HANDLE)
			{
				vkDestroySurfaceKHR(m_instance, m_surface, nullptr);
				std::cout << "Vulkan surface destroyed!" << std::endl;
				m_surface = VK_NULL_HANDLE;
			}
			});
	}

	WindowSurface::~WindowSurface()
	{
	}

	void WindowSurface::createSurface()
	{
		if (glfwCreateWindowSurface(m_instance, m_window, nullptr, &m_surface) != VK_SUCCESS)
		{
			throw std::runtime_error("failed to create window surface!");
		}
	}
}
