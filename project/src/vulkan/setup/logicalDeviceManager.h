#pragma once
#include <vulkan/vulkan.h>

#include "instanceManager.h"
#include "structs.h"
#include "physicalDeviceManager.h"

namespace QVR
{
	class LogicalDeviceManager final // + queue creation
	{
	public:
		LogicalDeviceManager(util::DeletionQueue& queue, PhysicalDeviceManager* physicalDeviceManager,InstanceManager* instanceManager , bool validation);
		~LogicalDeviceManager();
		LogicalDeviceManager(const LogicalDeviceManager&) = delete;
		LogicalDeviceManager& operator=(const LogicalDeviceManager&) = delete;
		LogicalDeviceManager(LogicalDeviceManager&&) = delete;
		LogicalDeviceManager& operator=(LogicalDeviceManager&&) = delete;

		VkDevice getLogicalDevice() const { return m_logicalDevice; }
		VkQueue getGraphicsQueue() const { return m_graphicsQueue; }
		VkQueue getPresentQueue() const { return m_presentQueue; }

	private:
		void createLogicalDevice(bool validation);

		util::DeletionQueue& m_deletionQueue;
		VkDevice m_logicalDevice{ VK_NULL_HANDLE };
		VkQueue m_graphicsQueue{ VK_NULL_HANDLE };
		VkQueue m_presentQueue{ VK_NULL_HANDLE };
		PhysicalDeviceManager* m_physicalDeviceManager;
		InstanceManager* m_instanceManager;
	};
}