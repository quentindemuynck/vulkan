#include "renderer.h"

namespace QVR
{
	Renderer::Renderer(VulkanContext& context)
		: m_vulkanContext(context)
	{
		m_syncObjects = new sync::syncObjects(m_vulkanContext.getLogicalDeviceManager()->getLogicalDevice(), m_vulkanContext.getDeletionQueue(), m_vulkanContext.MAX_FRAMES_IN_FLIGHT);
	}


	Renderer::~Renderer()
	{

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
		if (!beginDrawing(m_vulkanContext.getCommandPool()->getCommandBuffers().at(m_currentFrame)))
		{
			return;
		}

		for (auto& pass : m_passes)
		{
			
			if (pass)
			{
				beginPass(pass);

				pass->draw(m_vulkanContext.getCommandPool()->getCommandBuffers().at(m_currentFrame), m_currentFrame);

				endPass();
			}
			else
			{
				std::cerr << "Warning: Encountered a null pass in the renderer." << std::endl;
			}
		}

		endDrawing(m_vulkanContext.getCommandPool()->getCommandBuffers().at(m_currentFrame));

	}

	bool Renderer::beginDrawing(VkCommandBuffer commandBuffer)
	{
		m_syncObjects->getInFlightFences().at(m_currentFrame)->wait();


		VkResult result = vkAcquireNextImageKHR(
			m_vulkanContext.getLogicalDeviceManager()->getLogicalDevice(),
			m_vulkanContext.getSwapChain()->getSwapChain(),
			UINT64_MAX,
			m_syncObjects->getImageAvailableSemaphores().at(m_currentFrame)->get(),
			VK_NULL_HANDLE,
			&m_imageIndex);

		if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR)
		{
			m_vulkanContext.getSwapChain()->recreateSwapChain();
		}
		else if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR)
		{
			throw std::runtime_error("failed to acquire swap chain image!");
		}

		m_syncObjects->getInFlightFences().at(m_currentFrame)->reset();


		vkResetCommandBuffer(m_vulkanContext.getCommandPool()->getCommandBuffers().at(m_currentFrame), 0);


		VkCommandBufferBeginInfo beginInfo{};
		beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
		beginInfo.flags = 0; // Optional
		beginInfo.pInheritanceInfo = nullptr; // Optional

		if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS)
		{
			throw std::runtime_error("failed to begin recording command buffer!");
		}

		return true; // Indicate that drawing has begun successfully
	}

	void Renderer::endDrawing(VkCommandBuffer commandBuffer)
	{

		if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS) {
			throw std::runtime_error("failed to record command buffer!");
		}


		VkSubmitInfo submitInfo{};
		submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;

		VkSemaphore waitSemaphores[] = { m_syncObjects->getImageAvailableSemaphores().at(m_currentFrame)->get() };
		VkPipelineStageFlags waitStages[] = { VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT };
		submitInfo.waitSemaphoreCount = 1;
		submitInfo.pWaitSemaphores = waitSemaphores;
		submitInfo.pWaitDstStageMask = waitStages;

		submitInfo.commandBufferCount = 1;
		submitInfo.pCommandBuffers = &commandBuffer;

		VkSemaphore signalSemaphores[] = { m_syncObjects->getRenderFinishedSemaphores().at(m_currentFrame)->get() };
		submitInfo.signalSemaphoreCount = 1;
		submitInfo.pSignalSemaphores = signalSemaphores;

		if (vkQueueSubmit(m_vulkanContext.getLogicalDeviceManager()->getGraphicsQueue(), 1, &submitInfo, m_syncObjects->getInFlightFences().at(m_currentFrame)->get()) != VK_SUCCESS)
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


		VkResult result = vkQueuePresentKHR(m_vulkanContext.getLogicalDeviceManager()->getPresentQueue(), &presentInfo);

		//Check if the swap chain needs to be recreated
		if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR || m_vulkanContext.getSwapChain()->isFrameBuffersResized()) 
		{
			m_vulkanContext.getSwapChain()->setFrameBuffersResized(false);
			m_vulkanContext.getSwapChain()->recreateSwapChain();
		}
		else if (result != VK_SUCCESS) {
			throw std::runtime_error("failed to present swap chain image!");
		}

		m_currentFrame = (m_currentFrame + 1) % m_vulkanContext.MAX_FRAMES_IN_FLIGHT; // Cycle through frames

	}

	void Renderer::beginPass(IPass* pass)
	{


		VkRenderPassBeginInfo renderPassInfo{};
		renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
		renderPassInfo.renderPass = pass->getRenderPass()->get();
		renderPassInfo.framebuffer = m_vulkanContext.getSwapChain()->getFrameBuffers()[m_imageIndex];
		renderPassInfo.renderArea.offset = { 0, 0 };
		renderPassInfo.renderArea.extent = m_vulkanContext.getSwapChain()->getSwapChainExtent();

		std::array<VkClearValue, 2> clearValues{};
		clearValues[0].color = { {0.0f, 0.0f, 0.0f, 1.0f} };
		clearValues[1].depthStencil = { 1.0f, 0 };

		renderPassInfo.clearValueCount = static_cast<uint32_t>(clearValues.size());
		renderPassInfo.pClearValues = clearValues.data();


		vkCmdBeginRenderPass(m_vulkanContext.getCommandPool()->getCommandBuffers().at(m_currentFrame), &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);
		vkCmdBindPipeline(m_vulkanContext.getCommandPool()->getCommandBuffers().at(m_currentFrame), VK_PIPELINE_BIND_POINT_GRAPHICS, pass->getPipeline()->getPipeline());

		VkViewport viewport{};
		viewport.x = 0.0f;
		viewport.y = 0.0f;
		viewport.width = static_cast<float>(m_vulkanContext.getSwapChain()->getSwapChainExtent().width);
		viewport.height = static_cast<float>(m_vulkanContext.getSwapChain()->getSwapChainExtent().height);
		viewport.minDepth = 0.0f;
		viewport.maxDepth = 1.0f;
		vkCmdSetViewport(m_vulkanContext.getCommandPool()->getCommandBuffers().at(m_currentFrame), 0, 1, &viewport);

		VkRect2D scissor{};
		scissor.offset = { 0, 0 };
		scissor.extent = m_vulkanContext.getSwapChain()->getSwapChainExtent();
		vkCmdSetScissor(m_vulkanContext.getCommandPool()->getCommandBuffers().at(m_currentFrame), 0, 1, &scissor);
	}

	void Renderer::endPass()
	{
		vkCmdEndRenderPass(m_vulkanContext.getCommandPool()->getCommandBuffers().at(m_currentFrame));
	}
}
