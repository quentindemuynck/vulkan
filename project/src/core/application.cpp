#include "application.h"

namespace QVR
{
	void Application::init()
	{
		const util::vector2i windowSize = { 800, 600 };
		m_window = new Window("Vulkan Renderer - Quentin Demuynck", windowSize, false);

		m_vulkanContext = new VulkanContext(m_window->getWindow());
	}

	void Application::cleanup()
	{
		delete m_vulkanContext;
		m_vulkanContext = nullptr;

		glfwTerminate();

		delete m_window;
		m_window = nullptr;
	}

	void Application::mainLoop()
	{
		while (!glfwWindowShouldClose(m_window->getWindow())) 
		{
			glfwPollEvents();
		}
	}

	void Application::run()
	{
		init();
		mainLoop();
		cleanup();
	}
}
