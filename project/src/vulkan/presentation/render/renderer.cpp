#include "renderer.h"

namespace QVR
{
	Renderer::Renderer(VulkanContext& context)
		: m_vulkanContext(context)
	{
		m_commandPool = new CommandPool(*m_vulkanContext.getPhysicalDeviceManager(),* m_vulkanContext.getLogicalDeviceManager(), m_vulkanContext.getDeletionQueue());
	}


	Renderer::~Renderer()
	{
		delete m_commandPool; // Clean up the command pool
		m_commandPool = nullptr;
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
			beginDrawing(m_commandPool->getCommandBuffer(), 0);

			if (pass)
			{
				pass->draw(m_commandPool->getCommandBuffer(), 0); // Call the draw method of each pass
			}
			else
			{
				std::cerr << "Warning: Encountered a null pass in the renderer." << std::endl;
			}

			endDrawing(m_commandPool->getCommandBuffer());

		}
	}

	void Renderer::beginDrawing(VkCommandBuffer commandBuffer, uint32_t imageIndex)
	{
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
	}

}
