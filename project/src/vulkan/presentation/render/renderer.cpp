#include "renderer.h"

namespace QVR
{
	Renderer::Renderer(VulkanContext& context)
		: m_vulkanContext(context)
	{
		m_commandPool = new CommandPool(*m_vulkanContext.getPhysicalDeviceManager(),* m_vulkanContext.getLogicalDeviceManager(), m_vulkanContext.getDeletionQueue());
		m_syncObjects = new sync::syncObjects(m_vulkanContext.getLogicalDeviceManager()->getLogicalDevice(), m_vulkanContext.getDeletionQueue());	
	}


	Renderer::~Renderer()
	{
		delete m_commandPool; // Clean up the command pool
		m_commandPool = nullptr;

		delete m_syncObjects; // Clean up synchronization objects
		m_syncObjects = nullptr;
	}

	void Renderer::addPass(IPass* pass)
	{
		if (pass)
		{
			m_passes.push_back(pass);
		}
		else
		{
			throw std::runtime_error("Attempted to add a null pass to the renderer.");
		}
		std::cout << "Pass added to renderer!" << std::endl;
	}

	void Renderer::drawFrame()
	{

		for (auto& pass : m_passes)
		{
			beginDrawing(m_commandPool->getCommandBuffer());

			if (pass)
			{
				beginPass(pass);

				pass->draw(m_commandPool->getCommandBuffer(), m_imageIndex);

				endPass();
			}
			else
			{
				std::cerr << "Warning: Encountered a null pass in the renderer." << std::endl;
			}

			endDrawing(m_commandPool->getCommandBuffer());

		}
	}

	void Renderer::beginDrawing(VkCommandBuffer commandBuffer)
	{
		m_syncObjects->getInFlightFence()->wait();


		vkAcquireNextImageKHR(
			m_vulkanContext.getLogicalDeviceManager()->getLogicalDevice(),
			m_vulkanContext.getSwapChain()->getSwapChain(),
			UINT64_MAX,
			m_syncObjects->getImageAvailableSemaphore()->get(),
			VK_NULL_HANDLE,
			&m_imageIndex);

		vkResetCommandBuffer(m_commandPool->getCommandBuffer(), 0);


		VkCommandBufferBeginInfo beginInfo{};
		beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
		beginInfo.flags = 0; // Optional
		beginInfo.pInheritanceInfo = nullptr; // Optional

		if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS)
		{
			throw std::runtime_error("failed to begin recording command buffer!");
		}
	}

	void Renderer::endDrawing(VkCommandBuffer commandBuffer)
	{

		if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS) {
			throw std::runtime_error("failed to record command buffer!");
		}

		m_syncObjects->getInFlightFence()->reset();


		VkSubmitInfo submitInfo{};
		submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;

		VkSemaphore waitSemaphores[] = { m_syncObjects->getImageAvailableSemaphore()->get() };
		VkPipelineStageFlags waitStages[] = { VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT };
		submitInfo.waitSemaphoreCount = 1;
		submitInfo.pWaitSemaphores = waitSemaphores;
		submitInfo.pWaitDstStageMask = waitStages;

		submitInfo.commandBufferCount = 1;
		submitInfo.pCommandBuffers = &commandBuffer;

		VkSemaphore signalSemaphores[] = { m_syncObjects->getRenderFinishedSemaphore()->get() };
		submitInfo.signalSemaphoreCount = 1;
		submitInfo.pSignalSemaphores = signalSemaphores;

		if (vkQueueSubmit(m_vulkanContext.getLogicalDeviceManager()->getGraphicsQueue(), 1, &submitInfo, m_syncObjects->getInFlightFence()->get()) != VK_SUCCESS) 
		{
			throw std::runtime_error("failed to submit draw command buffer!");
		}

		VkPresentInfoKHR presentInfo{};
		presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;

		presentInfo.waitSemaphoreCount = 1;
		presentInfo.pWaitSemaphores = signalSemaphores;

		VkSwapchainKHR swapChains[] = { m_vulkanContext.getSwapChain()->getSwapChain() };
		presentInfo.swapchainCount = 1;
		presentInfo.pSwapchains = swapChains;
		presentInfo.pImageIndices = &m_imageIndex;

		presentInfo.pResults = nullptr; // Optional


		if (vkQueuePresentKHR(m_vulkanContext.getLogicalDeviceManager()->getPresentQueue(), &presentInfo) != VK_SUCCESS)
		{
			throw std::runtime_error("failed to present swap chain image!");
		}

	}

	void Renderer::beginPass(IPass* pass)
	{


		VkRenderPassBeginInfo renderPassInfo{};
		renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
		renderPassInfo.renderPass = pass->getRenderPass()->get();
		renderPassInfo.framebuffer = m_vulkanContext.getSwapChain()->getFrameBuffers()[m_imageIndex];
		renderPassInfo.renderArea.offset = { 0, 0 };
		renderPassInfo.renderArea.extent = m_vulkanContext.getSwapChain()->getSwapChainExtent();

		VkClearValue clearColor = { {{0.0f, 0.0f, 0.0f, 1.0f}} };
		renderPassInfo.clearValueCount = 1;
		renderPassInfo.pClearValues = &clearColor;


		vkCmdBeginRenderPass(m_commandPool->getCommandBuffer(), &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);
		vkCmdBindPipeline(m_commandPool->getCommandBuffer(), VK_PIPELINE_BIND_POINT_GRAPHICS, pass->getPipeline()->getPipeline());

		VkViewport viewport{};
		viewport.x = 0.0f;
		viewport.y = 0.0f;
		viewport.width = static_cast<float>(m_vulkanContext.getSwapChain()->getSwapChainExtent().width);
		viewport.height = static_cast<float>(m_vulkanContext.getSwapChain()->getSwapChainExtent().height);
		viewport.minDepth = 0.0f;
		viewport.maxDepth = 1.0f;
		vkCmdSetViewport(m_commandPool->getCommandBuffer(), 0, 1, &viewport);

		VkRect2D scissor{};
		scissor.offset = { 0, 0 };
		scissor.extent = m_vulkanContext.getSwapChain()->getSwapChainExtent();
		vkCmdSetScissor(m_commandPool->getCommandBuffer(), 0, 1, &scissor);
	}

	void Renderer::endPass()
	{
		vkCmdEndRenderPass(m_commandPool->getCommandBuffer());
	}
}
