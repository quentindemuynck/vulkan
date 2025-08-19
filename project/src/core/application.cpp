#include "application.h"

#include <chrono>

#include "simpleShaderPass.h"
#include "buffer.h"
#include "input.h"
#include "samplers.h"

namespace QVR
{
	void Application::init()
	{
		const glm::ivec2 windowSize = { 800, 600 };
		m_camera = new Camera();

		m_window = new Window("Vulkan Renderer - Quentin Demuynck", windowSize,m_camera ,true);
		QVR::Input::initialize(m_window->getWindow());

		m_vulkanContext = new VulkanContext(m_window);

		m_camera->setAspectRatio(static_cast<float>(m_vulkanContext->getSwapChain()->getSwapChainExtent().width) / static_cast<float>(m_vulkanContext->getSwapChain()->getSwapChainExtent().height));
		m_renderer = new Renderer(*m_vulkanContext);

		m_scene = new scene::Scene(m_vulkanContext, "scenes/Sponza/Sponza.gltf", m_materials, m_textures);

		scene::PointLight light;
		scene::DirectionalLight dirLight;

		light.color = glm::vec3{ 0.9f ,0.7f ,0.53f };
		light.intensity = 160.0f;
		light.position = glm::vec3{ 0.0f, 0.0f, 0.50f };
		light.range = 3.0f;

		m_scene->addPointLight(light);

		light.color = glm::vec3{ 0.2f ,0.3f ,0.8f };
		light.intensity = 250.0f;
		light.position = glm::vec3{ 8.0f, 0.0f, 0.5f };
		light.range = 6.0f;

		m_scene->addPointLight(light);

		light.color = glm::vec3{ 0.3f ,0.9f ,0.2f };
		light.intensity = 50.0f;
		light.position = glm::vec3{ -10.5, 0.2f, 0.3f };
		light.range = 1.0f;

		m_scene->addPointLight(light);


		dirLight.color = glm::vec3{ 1.0f, 0.95f, 0.9f };   
		dirLight.intensity = 4.f;                          
		dirLight.direction = glm::normalize(glm::vec3{ -0.0f, -0.0f, -0.98f });

		scene::Texture* skybox = new scene::Texture(m_vulkanContext, "hdrImages/lateAfternoon.hdr", scene::TextureSemantic::IBL, scene::ChannelPack::KeepRGBA());
		m_textures.push_back(skybox);

		m_scene->addDirectionalLight(dirLight);

		m_scene->fillGpuLightBuffer(m_vulkanContext);
		m_scene->calculateAABBB();


		m_equirectToCubePass = new EquirectToCubePass(*m_vulkanContext, skybox->getImage(), 1024, "../shaders/equirectToCube.frag.spv");
		m_irradianceConvolution = new EquirectToCubePass(*m_vulkanContext, m_equirectToCubePass->getCubeImage(), 64, "../shaders/irradianceConvolution.frag.spv");
		m_shadowMap = new ShadowMapping(*m_vulkanContext, m_scene);

		m_depthPrePass = new DepthPrePass(*m_vulkanContext, m_scene, m_camera);

		m_gBufferPass = new GBufferPass(*m_vulkanContext, m_scene, m_camera, m_depthPrePass->getDepthImage());

		m_lightPass = new LightingPass(*m_vulkanContext,m_gBufferPass->getAlbedoOutputs(), m_gBufferPass->getNormalOutputs(), 
			m_gBufferPass->getRoughnessOutputs(), m_gBufferPass->getMetallicOutputs(), m_scene, m_camera, m_depthPrePass->getDepthImage(),
			m_equirectToCubePass->getCubeImage(), m_irradianceConvolution->getCubeImage(), m_shadowMap->getShadowMap());

		m_blitPass = new BlitPass(*m_vulkanContext, m_lightPass->getHdrLightingOutputs());


		m_renderer->addPass(m_equirectToCubePass);
		m_renderer->addPass(m_irradianceConvolution);
		m_renderer->addPass(m_depthPrePass);
		m_renderer->addPass(m_shadowMap);
		m_renderer->addPass(m_gBufferPass);
		m_renderer->addPass(m_lightPass); 
		m_renderer->addPass(m_blitPass);


		m_window->setSwapChain(m_vulkanContext->getSwapChain()); // Set the swap chain in the window
		QVR::Input::setCursorLocked(true);
		m_vulkanContext->getDeviceAllocator()->printStats();


		}

	void Application::cleanup()
	{

		vkDeviceWaitIdle(m_vulkanContext->getLogicalDeviceManager()->getLogicalDevice());

		m_depthPrePass->freeImages();
		m_gBufferPass->freeImages();
		m_lightPass->freeImages();
		m_blitPass->freeImages();
		m_equirectToCubePass->freeImages();
		m_irradianceConvolution->freeImages();
		m_shadowMap->freeImages();

		for (auto tex : m_textures)
		{
			tex->getImage()->destroyImageAndAllocNow();
		}

		scene::Material::DestroyDefaults();


		delete m_vulkanContext;
		m_vulkanContext = nullptr;


		delete m_window;
		m_window = nullptr;

		delete m_renderer;
		m_renderer = nullptr;

		delete m_depthPrePass;
		m_depthPrePass = nullptr;

		delete m_gBufferPass;
		m_gBufferPass = nullptr;

		delete m_equirectToCubePass;
		m_equirectToCubePass = nullptr;

		delete m_irradianceConvolution;
		m_irradianceConvolution = nullptr;

		delete m_shadowMap;
		m_shadowMap = nullptr;

		delete m_lightPass;
		m_lightPass = nullptr;

		delete m_camera;
		m_camera = nullptr;

		delete m_blitPass;
		m_blitPass = nullptr;

		for (auto tex : m_textures)
		{
			delete tex;
		}

		for (auto mat : m_materials)
		{
			delete mat;
		}

		if (m_scene)
		{
			delete m_scene;
			m_scene = nullptr;
		}
		descriptors::DestroyGlobalDescriptorLayouts();
		samplers::DeleteGlobalSamplers();

		QVR::Input::shutdown();
	}

	void Application::mainLoop()
	{
		auto startTime = std::chrono::high_resolution_clock::now();
		static auto lastTime = startTime;

		while (!glfwWindowShouldClose(m_window->getWindow())) 
		{
			QVR::Input::poll();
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
		for (auto model : m_scene->getModels())
		{
			if (model)
			{
			//	model->rotate(glm::vec3(0.0f, 1.0f, 0.0f) * deltaTime * 50.0f);
			}
		}

		if (Input::wasKeyPressed(GLFW_KEY_TAB)) 
		{
			Input::setCursorLocked(!Input::isCursorLocked());
		}

		m_camera->update(deltaTime);
	}

	void Application::run()
	{
		init();
		mainLoop();
		cleanup();
	}
}
