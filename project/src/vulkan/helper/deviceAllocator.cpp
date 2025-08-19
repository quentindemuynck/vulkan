#include "deviceAllocator.h"

#include <fstream>

#include "logicalDeviceManager.h"
#include "physicalDeviceManager.h"
#include <stdexcept>

#include "debugMessenger.h"


namespace QVR
{
	namespace helper
	{
		DeviceAllocator::DeviceAllocator(LogicalDeviceManager* device, PhysicalDeviceManager* physicalDevice, InstanceManager* instance, util::DeletionQueue& m_deletionQueue)
			: m_device(device), m_physicalDevice(physicalDevice), m_instance(instance), m_deletionQueue(m_deletionQueue)
		{
			VmaAllocatorCreateInfo allocatorInfo = {};
			allocatorInfo.physicalDevice = m_physicalDevice->getPhysicalDevice();
			allocatorInfo.device = m_device->getLogicalDevice();
			allocatorInfo.instance = m_instance->getInstance();
			allocatorInfo.vulkanApiVersion = VK_API_VERSION_1_0;
			VkResult result = vmaCreateAllocator(&allocatorInfo, &m_allocator);

			if (result != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to create VMA allocator");
			}

			m_deletionQueue.push([this]() {
				// Cleanup the VMA allocator
				if (m_allocator != VK_NULL_HANDLE)
				{
					vmaDestroyAllocator(m_allocator);
					m_allocator = VK_NULL_HANDLE;
					std::cout << "VMA allocator destroyed." << std::endl;
				}
				});
		
		}


		VkResult DeviceAllocator::allocateMemory(VkMemoryRequirements memoryRequirements,
			VkMemoryPropertyFlags properties, VmaAllocation* memory)
		{
			VmaAllocationCreateInfo allocInfo = {};
			allocInfo.usage = VMA_MEMORY_USAGE_AUTO;
			allocInfo.requiredFlags = properties;
			VkResult result = vmaAllocateMemory(m_allocator, &memoryRequirements, &allocInfo, memory, nullptr);
			if (result != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to allocate memory");
			}
			return result;
		}

		void DeviceAllocator::freeMemory(VmaAllocation memory)
		{
			if (memory != VK_NULL_HANDLE)
			{
				vmaFreeMemory(m_allocator, memory);
			}
		}

		void DeviceAllocator::printStats()
		{
			char* statsString = nullptr;
			vmaBuildStatsString(m_allocator, &statsString, true);
			std::ofstream file("vma_stats.json");
			file << statsString;
			vmaFreeStatsString(m_allocator, statsString);

		}

		VmaAllocator DeviceAllocator::getAllocator() const
		{
			return m_allocator;
		}
	}
}
