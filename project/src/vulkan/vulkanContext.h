#pragma once
#include "structs.h"
#include "instanceManager.h"
#include "debugMessenger.h"
#include "logicalDeviceManager.h"
#include "physicalDeviceManager.h"

namespace QVR
{
	class VulkanContext final
	{
	public:
		VulkanContext();
		~VulkanContext();
		VulkanContext(const VulkanContext&) = delete;
		VulkanContext& operator=(const VulkanContext&) = delete;
		VulkanContext(VulkanContext&&) = delete;
		VulkanContext& operator=(VulkanContext&&) = delete;

		void init();
		void shutdown();
	private:

		util::DeletionQueue  m_deletionQueue;
		InstanceManager* m_instanceManager = nullptr;
		DebugMessenger* m_debugMessenger = nullptr;
		PhysicalDeviceManager* m_physicalDeviceManager = nullptr;
		LogicalDeviceManager* m_logicalDeviceManager = nullptr;
	};
}
