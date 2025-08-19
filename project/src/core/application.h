#pragma once
#include "blitPass.h"
#include "depthPrePass.h"
#include "gBufferPass.h"
#include "window.h"
#include "vulkanContext.h"
#include "renderer.h"
#include "simpleShaderPass.h"
#include "texture.h"
#include "lightingPass.h"
#include "equirectToCubePass.h"
#include "shadowMapping.h"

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

		DepthPrePass* m_depthPrePass{ nullptr };
		GBufferPass* m_gBufferPass{ nullptr };
		EquirectToCubePass* m_equirectToCubePass{ nullptr };
		EquirectToCubePass* m_irradianceConvolution{ nullptr };
		ShadowMapping* m_shadowMap{ nullptr };
		LightingPass* m_lightPass{ nullptr };
		BlitPass* m_blitPass{ nullptr };

		const std::string MODEL_PATH = "models/viking_room.obj";
		const std::string TEXTURE_PATH = "textures/viking_room.png";

		// APP MANAGES MATERIALS AND TEXTURES

		std::vector<scene::Texture*> m_textures;
		std::vector<scene::Material*> m_materials;
	};
}



