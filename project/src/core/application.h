#pragma once
#include "window.h"
#include "vulkanContext.h"

namespace QVR
{
	class Application final
	{
	public:
		Application() = default;
		~Application() = default;
		void run();
	private:
		void init();
		void cleanup();
		void mainLoop();

		Window* m_window;
		VulkanContext* m_vulkanContext;
	};
}



