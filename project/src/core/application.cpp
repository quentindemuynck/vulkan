#include "application.h"

namespace QVR
{
	Application::Application()
	{
		const util::vector2i windowSize = { 800, 600 };
		m_window = new Window("Vulkan Renderer - Quentin Demuynck", windowSize, false);
	}

	Application::~Application()
	{
		delete m_window;
		m_window = nullptr;
	}

	void Application::init()
	{
	}

	void Application::cleanup()
	{
		glfwTerminate();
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
