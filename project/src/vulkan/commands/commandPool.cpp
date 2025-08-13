#include "commandPool.h"

namespace QVR
{
	CommandPool::CommandPool(PhysicalDeviceManager& physicalDeviceManager, LogicalDeviceManager& logicalDeviceManager, util::DeletionQueue& deletionQueue,const int maxFramesInFlight)
		: m_physicalDeviceManager(physicalDeviceManager),
		m_logicalDeviceManager(logicalDeviceManager),
		m_deletionQueue(deletionQueue)
	{
		createCommandPool();
		createCommandBuffers(maxFramesInFlight);

		m_deletionQueue.push([this]() { destroyCommandPool(); });
	}

	VkCommandBuffer CommandPool::beginSingleUse() const
	{
		VkCommandBufferAllocateInfo allocInfo{};
		allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		allocInfo.commandPool = m_commandPool;
		allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		allocInfo.commandBufferCount = 1;
		VkCommandBuffer commandBuffer;
		if (vkAllocateCommandBuffers(m_logicalDeviceManager.getLogicalDevice(), &allocInfo, &commandBuffer) != VK_SUCCESS)
		{
			throw std::runtime_error("failed to allocate command buffer!");
		}
		VkCommandBufferBeginInfo beginInfo{};
		beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
		beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; // One time submit
		if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS)
		{
			throw std::runtime_error("failed to begin command buffer!");
		}
		return commandBuffer;
	}

	void CommandPool::endSingleUse(VkCommandBuffer cmd, VkQueue queue) const
	{
		if (vkEndCommandBuffer(cmd) != VK_SUCCESS)
		{
			throw std::runtime_error("failed to end command buffer!");
		}
		VkSubmitInfo submitInfo{};
		submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
		submitInfo.commandBufferCount = 1;
		submitInfo.pCommandBuffers = &cmd;
		if (vkQueueSubmit(queue, 1, &submitInfo, VK_NULL_HANDLE) != VK_SUCCESS)
		{
			throw std::runtime_error("failed to submit command buffer!");
		}

		vkQueueWaitIdle(queue);
		vkFreeCommandBuffers(m_logicalDeviceManager.getLogicalDevice(), m_commandPool, 1, &cmd);
		std::cout << "Single use command buffer executed successfully!" << std::endl;
	}

	void CommandPool::createCommandPool()
	{
		PhysicalDeviceManager::QueueFamilyIndices queueFamilyIndices =  m_physicalDeviceManager.findQueueFamilies(m_physicalDeviceManager.getPhysicalDevice());

		VkCommandPoolCreateInfo poolInfo{};
		poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
		poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
		poolInfo.queueFamilyIndex = queueFamilyIndices.graphicsFamily.value();

		if (vkCreateCommandPool(m_logicalDeviceManager.getLogicalDevice(), &poolInfo, nullptr, &m_commandPool) != VK_SUCCESS) 
		{
			throw std::runtime_error("failed to create command pool!");
		}
		std::cout << "Command pool created successfully!" << std::endl;
	}

	void CommandPool::createCommandBuffers(int amount)
	{
		m_commandBuffers.resize(amount);

		VkCommandBufferAllocateInfo allocInfo{};
		allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		allocInfo.commandPool = m_commandPool;
		allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; 
		allocInfo.commandBufferCount = (uint32_t) m_commandBuffers.size();
		if (vkAllocateCommandBuffers(m_logicalDeviceManager.getLogicalDevice(), &allocInfo, m_commandBuffers.data()) != VK_SUCCESS)
		{
			throw std::runtime_error("failed to allocate command buffer!");
		}
		std::cout << "Command buffer allocated successfully!" << std::endl;
	}

	void CommandPool::destroyCommandPool()
	{
		if (m_commandPool != VK_NULL_HANDLE)
		{
			vkDestroyCommandPool(m_logicalDeviceManager.getLogicalDevice(), m_commandPool, nullptr);
			m_commandPool = VK_NULL_HANDLE;
			std::cout << "Command pool destroyed!" << std::endl;
		}
	}
}




