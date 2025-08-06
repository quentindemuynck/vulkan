#include "buffer.h"

#include <iostream>
#include <stdexcept>
#include "deviceAllocator.h"

namespace QVR
{
	namespace helper
	{
		Buffer::Buffer(VkDeviceSize size, VkBufferUsageFlags usage, VmaMemoryUsage memoryUsage, util::DeletionQueue& deletionQueue, DeviceAllocator* deviceAllocator)
			: m_deletionQueue(deletionQueue), m_deviceAllocator(deviceAllocator), m_size(size)
		{
			create(size, usage, memoryUsage);
			m_deletionQueue.push([this]() { destroy(); });
		}


		void Buffer::create(VkDeviceSize size, VkBufferUsageFlags usage, VmaMemoryUsage memoryUsage)
		{
			m_size = size;
			VkBufferCreateInfo bufferInfo = {};
			bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
			bufferInfo.size = size;
			bufferInfo.usage = usage;
			bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
			VmaAllocationCreateInfo allocInfo = {};
			allocInfo.usage = memoryUsage;
			VkResult result = vmaCreateBuffer(m_deviceAllocator->getAllocator(), &bufferInfo, &allocInfo, &m_buffer, &m_allocation, &m_allocationInfo);
			if (result != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to create buffer");
			}
		}

		void Buffer::destroy()
		{
			if (m_buffer != VK_NULL_HANDLE)
			{
				vmaDestroyBuffer(m_deviceAllocator->getAllocator(), m_buffer, m_allocation);
				m_buffer = VK_NULL_HANDLE;
				m_allocation = VK_NULL_HANDLE;
				m_size = 0;
				std::cout << "Buffer destroyed." << std::endl;
			}
		}

		void Buffer::upload(const void* src, VkDeviceSize size)
		{
			if (size > m_size)
			{
				throw std::runtime_error("Upload size exceeds buffer size");
			}
			void* data;
			VkResult result = vmaMapMemory(m_deviceAllocator->getAllocator(), m_allocation, &data); // Map the memory of the buffer
			if (result != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to map memory for buffer upload");
			}
			std::memcpy(data, src, static_cast<size_t>(size)); // Copy the data to the mapped memory
			vmaUnmapMemory(m_deviceAllocator->getAllocator(), m_allocation); // Unmap the memory after copying
		}
	}
}
