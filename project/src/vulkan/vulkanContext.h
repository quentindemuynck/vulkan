#pragma once
#include "structs.h"
#include "instanceManager.h"
#include "debugMessenger.h"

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
	};
}
