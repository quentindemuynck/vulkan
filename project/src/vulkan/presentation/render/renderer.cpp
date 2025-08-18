#include "renderer.h"

#include <algorithm>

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
			m_vulkanContext.getSwapChain()->addPass(pass);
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
			if (!pass) continue;
			
			if (!pass->hasOffscreenPlan())
			{
				beginPass(pass);

				pass->draw(m_vulkanContext.getCommandPool()->getCommandBuffers().at(m_currentFrame), m_currentFrame);

				endPass();
			}
			else if (!m_offScreenPassesCalled)
			{
				const auto plan = pass->offscreenTarget();
				renderPlan(m_vulkanContext.getCommandPool()->getCommandBuffers().at(m_currentFrame), *pass, plan);
			}
		}
		m_offScreenPassesCalled = true;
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

		if (result == VK_ERROR_OUT_OF_DATE_KHR) {
			m_vulkanContext.getSwapChain()->recreateSwapChain();
			return false;
		}
		else if (result == VK_SUBOPTIMAL_KHR) {
			m_vulkanContext.getSwapChain()->recreateSwapChain();
			return false;
		}
		else if (result != VK_SUCCESS) {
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

		if (std::any_of(m_passes.begin(), m_passes.end(), [](IPass* p) { return p && p->isSwapchainUsed(); })) {
			m_vulkanContext.getSwapChain()->cmdTransitionToPresent(commandBuffer, m_imageIndex);
		}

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
		pass->update(m_vulkanContext.getCommandPool()->getCommandBuffers().at(m_currentFrame), m_currentFrame);

		VkRenderingAttachmentInfo depthAttachment{};
		if (pass->getDepthImage())
		{
			const auto access = pass->getDepthAccess();
			const VkImageLayout desiredLayout =
				(access == DepthAccess::ReadOnly)
				? VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL
				: VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

			pass->getDepthImage()->cmdTransition(
				m_vulkanContext.getCommandPool()->getCommandBuffers().at(m_currentFrame),
				desiredLayout);

			depthAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
			depthAttachment.imageView = pass->getDepthImage()->getImageView();
			depthAttachment.imageLayout = pass->getDepthImage()->getImageLayout();

			if (access == DepthAccess::ReadOnly) 
			{
				depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;      
				depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
			}
			else {
				depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
				depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
				depthAttachment.clearValue.depthStencil = { 1.0f, 0 };
			}
		}


		std::vector<VkRenderingAttachmentInfo> colorAttachments{};
		colorAttachments.reserve(pass->getColorImages().size() + 1);

		if (pass->isSwapchainUsed())
		{
			m_vulkanContext.getSwapChain()->cmdTransitionToColorAttachment(
				m_vulkanContext.getCommandPool()->getCommandBuffers().at(m_currentFrame),
				m_imageIndex);

			VkRenderingAttachmentInfo swapchainAttachment{};
			swapchainAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
			swapchainAttachment.imageView = m_vulkanContext.getSwapChain()->getSwapChainImageViews().at(m_imageIndex);
			swapchainAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
			swapchainAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
			swapchainAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
			swapchainAttachment.clearValue.color = { {0.0f, 0.0f, 0.0f, 1.0f} };
			colorAttachments.push_back(swapchainAttachment);
		}

		if (!pass->getColorImages().empty())
		{
			for (const auto& colorImage : pass->getColorImages())
			{
				colorImage.at(m_currentFrame).image->cmdTransition(
					m_vulkanContext.getCommandPool()->getCommandBuffers().at(m_currentFrame),
					colorImage.at(m_currentFrame).neededLayout);

				VkRenderingAttachmentInfo colorAttachmentInfo{};
				colorAttachmentInfo.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
				colorAttachmentInfo.imageView = colorImage.at(m_currentFrame).image->getImageView();
				colorAttachmentInfo.imageLayout = colorImage.at(m_currentFrame).image->getImageLayout();
				colorAttachmentInfo.loadOp = colorImage.at(m_currentFrame).loadOp;
				colorAttachmentInfo.storeOp = colorImage.at(m_currentFrame).storeOp;
				colorAttachmentInfo.clearValue.color = { {0.0f, 0.0f, 0.0f, 1.0f} };
				colorAttachments.push_back(colorAttachmentInfo);
			}

		}
		
		

		

		VkRenderingInfo renderInfo{};
		renderInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
		renderInfo.renderArea.offset = { 0, 0 };
		renderInfo.renderArea.extent = m_vulkanContext.getSwapChain()->getSwapChainExtent();
		renderInfo.layerCount = 1;
		renderInfo.colorAttachmentCount = static_cast<uint32_t>(colorAttachments.size());
		renderInfo.pColorAttachments = colorAttachments.size() > 0 ? colorAttachments.data() : nullptr;
		renderInfo.pDepthAttachment = pass->getDepthImage() ? &depthAttachment : nullptr;


		vkCmdBeginRendering(m_vulkanContext.getCommandPool()->getCommandBuffers().at(m_currentFrame), &renderInfo);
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
		vkCmdEndRendering(m_vulkanContext.getCommandPool()->getCommandBuffers().at(m_currentFrame));
	}

	void Renderer::renderPlan(VkCommandBuffer cmd, IPass& pass, const RenderTargetPlan& plan)
	{
		if (!plan.image || plan.extent.width == 0 || plan.extent.height == 0) return;

		plan.image->cmdTransition(cmd, plan.writeLayout);

		VkViewport vp{ 0, 0, float(plan.extent.width), float(plan.extent.height), 0.0f, 1.0f };
		VkRect2D   sc{ {0,0}, plan.extent };
		vkCmdSetViewport(cmd, 0, 1, &vp);
		vkCmdSetScissor(cmd, 0, 1, &sc);

		const bool isCube = plan.image->isCube();
		for (uint32_t layer = 0; layer < plan.layers; ++layer)
		{
			VkImageView layerView = VK_NULL_HANDLE;
			if (plan.layers == 1) {
				layerView = plan.image->getImageView();
			}
			else if (isCube && plan.layers == 6) {
				layerView = plan.image->getFaceImageView(layer);
			}
			else {
				// if later support 2D arrays, add getArrayLayerView(layer).
				layerView = plan.image->getImageView(); 
			}

			VkRenderingAttachmentInfo color{};
			color.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
			color.imageView = layerView;
			color.imageLayout = plan.writeLayout;
			color.loadOp = plan.loadOp;
			color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
			color.clearValue = plan.clearValue;

			VkRenderingInfo ri{};
			ri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
			ri.renderArea = { {0,0}, plan.extent };
			ri.layerCount = 1;
			ri.colorAttachmentCount = 1;
			ri.pColorAttachments = &color;

			vkCmdBeginRendering(cmd, &ri);
			pass.record(cmd, layer);               
			vkCmdEndRendering(cmd);
		}

		plan.image->cmdTransition(cmd, plan.finalLayout);
	}

}
