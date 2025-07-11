#pragma once
#include "window.h"

namespace QVR
{
	class Application final
	{
	public:
		Application();
		~Application();
		void run();
	private:
		void init();
		void cleanup();
		void mainLoop();

		Window* m_window;
	};
}



