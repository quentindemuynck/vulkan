#pragma once
#include "structs.h"
#include "instanceManager.h"
#include "debugMessenger.h"
#include "deviceAllocator.h"
#include "logicalDeviceManager.h"
#include "physicalDeviceManager.h"
#include "swapChain.h"
#include "windowSurface.h"

namespace QVR
{
	class VulkanContext final
	{
	public:
		VulkanContext(Window* window);
		~VulkanContext();
		VulkanContext(const VulkanContext&) = delete;
		VulkanContext& operator=(const VulkanContext&) = delete;
		VulkanContext(VulkanContext&&) = delete;
		VulkanContext& operator=(VulkanContext&&) = delete;

		void shutdown();

		InstanceManager* getInstanceManager() const { return m_instanceManager; }
		DebugMessenger* getDebugMessenger() const { return m_debugMessenger; }
		WindowSurface* getWindowSurface() const { return m_windowSurface; }
		PhysicalDeviceManager* getPhysicalDeviceManager() const { return m_physicalDeviceManager; }
		LogicalDeviceManager* getLogicalDeviceManager() const { return m_logicalDeviceManager; }
		SwapChain* getSwapChain() const { return m_swapChain; }
		helper::DeviceAllocator* getDeviceAllocator() const { return m_deviceAllocator; }

		util::DeletionQueue& getDeletionQueue() { return m_deletionQueue; }
	private:
		void init(Window* window);

		util::DeletionQueue  m_deletionQueue;
		InstanceManager* m_instanceManager = nullptr;
		DebugMessenger* m_debugMessenger = nullptr;
		WindowSurface* m_windowSurface = nullptr;
		PhysicalDeviceManager* m_physicalDeviceManager = nullptr;
		LogicalDeviceManager* m_logicalDeviceManager = nullptr;
		helper::DeviceAllocator* m_deviceAllocator = nullptr;
		SwapChain* m_swapChain = nullptr;
	};
}
