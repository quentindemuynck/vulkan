#pragma once
#include "commandPool.h"
#include "structs.h"
#include "instanceManager.h"
#include "debugMessenger.h"
#include "descriptorAllocator.h"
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
		descriptors::DescriptorAllocator* getDescriptorAllocator() const { return m_descriptorAllocator; }

		util::DeletionQueue& getDeletionQueue() { return m_deletionQueue; }
		CommandPool* getCommandPool() const { return m_commandPool; }

		const int MAX_FRAMES_IN_FLIGHT = 2; // Maximum number of frames in flight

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
		CommandPool* m_commandPool; // Command pool for command buffers
		descriptors::DescriptorAllocator* m_descriptorAllocator{ nullptr }; // Descriptor allocator for managing descriptor sets

	};
}
