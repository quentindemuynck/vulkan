#include "simpleShaderPass.h"

namespace QVR
{
	SimpleShaderPass::SimpleShaderPass(VulkanContext& context, scene::Scene* scene):
		m_vulkanContext(context), m_scene(scene)
	{
		createPass();
		m_renderPass = new RenderPass(m_vulkanContext.getDeletionQueue(), m_vulkanContext.getLogicalDeviceManager()->getLogicalDevice(),
			m_vulkanContext.getSwapChain()->getSwapChainImageFormat());
		std::cout << "Simple shader pass created!" << std::endl;
	}

	SimpleShaderPass::~SimpleShaderPass()
	{
		if (m_renderPass != nullptr)
		{
			delete m_renderPass;
			m_renderPass = nullptr;
		}

		if (m_pipeline != nullptr)
		{
			delete m_pipeline;
			m_pipeline = nullptr;
		}
	}

	void SimpleShaderPass::draw(VkCommandBuffer commandBuffer, uint32_t imageIndex)
	{
		for (auto& model : m_scene->getModels())
		{
			if (model)
			{
				model->draw(commandBuffer, m_pipeline);
			}
			else
			{
				std::cerr << "Warning: Encountered a null model in the scene." << std::endl;
			}
		}
	}

	void SimpleShaderPass::createPass()
	{
		createPipeline();
	}

	void SimpleShaderPass::createPipeline()
	{
		m_renderPass = new RenderPass(m_vulkanContext.getDeletionQueue(),
			m_vulkanContext.getLogicalDeviceManager()->getLogicalDevice(),
			m_vulkanContext.getSwapChain()->getSwapChainImageFormat());

		m_pipeline = new Pipeline(m_vulkanContext.getDeletionQueue(),
			m_vulkanContext.getLogicalDeviceManager()->getLogicalDevice(),
			*m_vulkanContext.getSwapChain(), m_renderPass->get(),
			"../shaders/shader.vert.spv", "../shaders/shader.frag.spv", "SimpleShaderPass");

	}
}
