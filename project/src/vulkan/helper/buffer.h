#pragma once
#include <vma/vk_mem_alloc.h>
#include <vulkan/vulkan.h>

#include "commandPool.h"
#include "structs.h"


namespace QVR
{
	namespace helper
	{
		class DeviceAllocator;

		class Buffer final
		{
		public:
			Buffer(VkDeviceSize size, VkBufferUsageFlags usage, VmaMemoryUsage memoryUsage, DeviceAllocator* deviceAllocator);
			Buffer() = delete;
			Buffer(Buffer&&) = delete;
			Buffer& operator=(const Buffer&) = delete;
			Buffer& operator=(Buffer&&) = delete;
			~Buffer() = default;
			void create(VkDeviceSize size, VkBufferUsageFlags usage, VmaMemoryUsage memoryUsage);
			void destroy();
			VkBuffer getBuffer() const { return m_buffer; }
			VmaAllocation getAllocation() const { return m_allocation; }
			VmaAllocationInfo getAllocationInfo() const { return m_allocationInfo; }
			VkDeviceSize getSize() const { return m_size; }

			void upload(const void* src, VkDeviceSize size);
			void copyData(Buffer* srcBuffer, VkDeviceSize size, CommandPool& cmd, LogicalDeviceManager& logicalDevice, VkDeviceSize dstOffset = 0, VkDeviceSize srcOffset = 0);

		protected:

			VkBuffer m_buffer{ VK_NULL_HANDLE };
			VmaAllocation m_allocation{ VK_NULL_HANDLE };
			VmaAllocationInfo m_allocationInfo{};
			VkDeviceSize m_size{ 0 };
			DeviceAllocator* m_deviceAllocator{ nullptr };

		};
	}
}