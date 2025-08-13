#pragma once
#include <vulkan/vulkan_core.h>

#include "logicalDeviceManager.h"
#include "physicalDeviceManager.h"

namespace QVR
{
	class CommandPool final
	{
	public:
		CommandPool(PhysicalDeviceManager& physicalDeviceManager, LogicalDeviceManager& logicalDeviceManager, util::DeletionQueue& deletionQueue, const int maxFramesInFlight);
		CommandPool(const CommandPool&) = delete;
		CommandPool(CommandPool&&) = delete;
		CommandPool& operator=(const CommandPool&) = delete;
		CommandPool& operator=(CommandPool&&) = delete;
		virtual ~CommandPool() = default;

		VkCommandPool getCommandPool() const { return m_commandPool; }
		std::vector<VkCommandBuffer> getCommandBuffers() const { return m_commandBuffers; }

		VkCommandBuffer beginSingleUse() const;
		void endSingleUse(VkCommandBuffer cmd, VkQueue queue) const;

	private:
		void createCommandPool();
		void createCommandBuffers(int amount);

		void destroyCommandPool();

		VkCommandPool m_commandPool{ VK_NULL_HANDLE };
		std::vector<VkCommandBuffer> m_commandBuffers{ VK_NULL_HANDLE };

		PhysicalDeviceManager& m_physicalDeviceManager;
		LogicalDeviceManager& m_logicalDeviceManager;
		util::DeletionQueue& m_deletionQueue;
	};
}
