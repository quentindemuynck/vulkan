#include "simpleShaderPass.h"

namespace QVR
{
	SimpleShaderPass::SimpleShaderPass(VulkanContext& context):
		m_vulkanContext(context)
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
		if (m_pipeline == nullptr)
		{
			createPipeline();
		}

		VkRenderPassBeginInfo renderPassInfo{};
		renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
		renderPassInfo.renderPass = m_renderPass->get();
		renderPassInfo.framebuffer = m_vulkanContext.getSwapChain()->getFrameBuffers()[imageIndex]; 
		renderPassInfo.renderArea.offset = { 0, 0 };
		renderPassInfo.renderArea.extent = m_vulkanContext.getSwapChain()->getSwapChainExtent();

		VkClearValue clearColor = { {{0.0f, 0.0f, 0.0f, 1.0f}} };
		renderPassInfo.clearValueCount = 1;
		renderPassInfo.pClearValues = &clearColor;

		vkCmdBeginRenderPass(commandBuffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);
		vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipeline->getPipeline());

		VkViewport viewport{};
		viewport.x = 0.0f;
		viewport.y = 0.0f;
		viewport.width = static_cast<float>(m_vulkanContext.getSwapChain()->getSwapChainExtent().width);
		viewport.height = static_cast<float>(m_vulkanContext.getSwapChain()->getSwapChainExtent().height);
		viewport.minDepth = 0.0f;
		viewport.maxDepth = 1.0f;
		vkCmdSetViewport(commandBuffer, 0, 1, &viewport);

		VkRect2D scissor{};
		scissor.offset = { 0, 0 };
		scissor.extent = m_vulkanContext.getSwapChain()->getSwapChainExtent();
		vkCmdSetScissor(commandBuffer, 0, 1, &scissor);



		vkCmdDraw(commandBuffer, 3, 1, 0, 0);

		vkCmdEndRenderPass(commandBuffer);

		std::cout << "Simple shader pass drawn!" << std::endl;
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
