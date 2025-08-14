#include "application.h"

#include <chrono>

#include "simpleShaderPass.h"
#include "buffer.h"

namespace QVR
{
	void Application::init()
	{
		const glm::ivec2 windowSize = { 800, 600 };
		m_camera = new Camera();

		m_window = new Window("Vulkan Renderer - Quentin Demuynck", windowSize,m_camera ,true);

		m_vulkanContext = new VulkanContext(m_window);

		m_camera->setAspectRatio(static_cast<float>(m_vulkanContext->getSwapChain()->getSwapChainExtent().width) / static_cast<float>(m_vulkanContext->getSwapChain()->getSwapChainExtent().height));
		//m_camera->lookAt(glm::vec3(0.0f, 0.0f, 0.0f));
		m_renderer = new Renderer(*m_vulkanContext);

		// Initialize the scene and models

		m_texture = new scene::Texture(m_vulkanContext, TEXTURE_PATH);
		m_material = new scene::Material(m_vulkanContext);
		m_material->setDiffuseTexture(m_texture);

		m_models.clear(); // Clear any existing models
		auto* model = new scene::Model(m_vulkanContext, MODEL_PATH);
		auto* model2 = new scene::Model(m_vulkanContext, MODEL_PATH);


		model->setMaterial(m_material); // Set the material for the model
		model2->setMaterial(m_material); // Set the material for the second model

		model2->scale(glm::vec3{ 0.5, 0.5 ,0.5 });

		m_models.push_back(std::move(model));
		m_models.push_back(std::move(model2));
		m_scene = new scene::Scene(m_models); 

		m_simpleShaderPass = new SimpleShaderPass(*m_vulkanContext, m_scene, m_camera);
		m_renderer->addPass(m_simpleShaderPass); // Add a simple shader pass to the renderer

		m_vulkanContext->getSwapChain()->createFrameBuffers(*m_simpleShaderPass);
		m_window->setSwapChain(m_vulkanContext->getSwapChain()); // Set the swap chain in the window

	}

	void Application::cleanup()
	{
		delete m_vulkanContext;
		m_vulkanContext = nullptr;

		glfwTerminate();

		delete m_window;
		m_window = nullptr;

		delete m_renderer;
		m_renderer = nullptr;

		delete m_simpleShaderPass;
		m_simpleShaderPass = nullptr;

		delete m_camera;
		m_camera = nullptr;

		if (m_scene)
		{
			delete m_scene; 
			m_scene = nullptr;
		}

		for (auto model : m_models)
		{
			delete model; 
			model = nullptr;
		}

	}

	void Application::mainLoop()
	{
		auto startTime = std::chrono::high_resolution_clock::now();
		static auto lastTime = startTime;

		while (!glfwWindowShouldClose(m_window->getWindow())) 
		{

			glfwPollEvents();
			auto now = std::chrono::high_resolution_clock::now();
			float deltaTime = std::chrono::duration<float, std::chrono::seconds::period>(now - lastTime).count();
			lastTime = now;

			m_renderer->drawFrame();
			update(deltaTime);
		}

		vkDeviceWaitIdle(m_vulkanContext->getLogicalDeviceManager()->getLogicalDevice());
	}

	void Application::update(float deltaTime)
	{
		for (auto model : m_models)
		{
			if (model)
			{
				model->rotate(glm::vec3(0.0f, 0.0f, 1.0f) * deltaTime * 50.0f);
			}
		}
	}

	void Application::run()
	{
		init();
		mainLoop();
		cleanup();
	}
}
