#pragma once
#include <vma/vk_mem_alloc.h>
#include "structs.h"

namespace QVR
{
}

namespace QVR
{
	class LogicalDeviceManager;
	class PhysicalDeviceManager;
	class InstanceManager;

	namespace helper
	{
		class DeviceAllocator final
		{
		public:
			DeviceAllocator(LogicalDeviceManager* device, PhysicalDeviceManager* physicalDevice, InstanceManager* instance, util::DeletionQueue& m_deletionQueue);
			~DeviceAllocator();
			VkResult allocateMemory(VkMemoryRequirements memoryRequirements, VkMemoryPropertyFlags properties, VmaAllocation* memory);
			void freeMemory(VmaAllocation memory);
			VmaAllocator getAllocator() const;
		private:
			LogicalDeviceManager* m_device;
			PhysicalDeviceManager* m_physicalDevice;
			InstanceManager* m_instance;
			util::DeletionQueue& m_deletionQueue;

			VmaAllocator m_allocator;
		};
	}
}
