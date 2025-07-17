#pragma once
#include <vulkan/vulkan_core.h>

#include "logicalDeviceManager.h"
#include "physicalDeviceManager.h"

namespace QVR
{
	class CommandPool final
	{
	public:
		CommandPool(PhysicalDeviceManager& physicalDeviceManager, LogicalDeviceManager& logicalDeviceManager, util::DeletionQueue& deletionQueue);
		CommandPool(const CommandPool&) = delete;
		CommandPool(CommandPool&&) = delete;
		CommandPool& operator=(const CommandPool&) = delete;
		CommandPool& operator=(CommandPool&&) = delete;
		virtual ~CommandPool() = default;

		VkCommandPool getCommandPool() const { return m_commandPool; }
		VkCommandBuffer getCommandBuffer() const { return m_commandBuffer; }

	private:
		void createCommandPool();
		void createCommandBuffer();

		void destroyCommandPool();

		VkCommandPool m_commandPool{ VK_NULL_HANDLE };
		VkCommandBuffer m_commandBuffer{ VK_NULL_HANDLE };

		PhysicalDeviceManager& m_physicalDeviceManager;
		LogicalDeviceManager& m_logicalDeviceManager;
		util::DeletionQueue& m_deletionQueue;
	};
}
