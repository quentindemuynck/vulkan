#pragma once
#include "window.h"
#include "vulkanContext.h"
#include "renderer.h"
#include "simpleShaderPass.h"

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

		void update(float deltaTime);


		Window* m_window;
		VulkanContext* m_vulkanContext;
		Renderer* m_renderer;
		scene::Scene* m_scene{ nullptr };
		std::vector<scene::Model*> m_models{ nullptr };
		Camera* m_camera{ nullptr };

		SimpleShaderPass* m_simpleShaderPass{ nullptr };
	};
}



