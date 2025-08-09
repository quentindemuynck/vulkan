#include "buffer.h"

#include <iostream>
#include <stdexcept>
#include "deviceAllocator.h"

namespace QVR
{
	namespace helper
	{
		Buffer::Buffer(VkDeviceSize size, VkBufferUsageFlags usage, VmaMemoryUsage memoryUsage, DeviceAllocator* deviceAllocator)
			:  m_deviceAllocator(deviceAllocator), m_size(size)
		{
			create(size, usage, memoryUsage);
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
			if (!m_buffer)
				return;
			if (!m_deviceAllocator)
				return;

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

		void Buffer::copyData(Buffer* srcBuffer, VkDeviceSize size, CommandPool& cmd, LogicalDeviceManager& logicalDevice, VkDeviceSize dstOffset, VkDeviceSize srcOffset)
		{
			if (srcBuffer == nullptr || srcBuffer->getBuffer() == VK_NULL_HANDLE)
			{
				throw std::runtime_error("Source buffer is not initialized.");
			}
			if (size > srcBuffer->getSize() || size > m_size)
			{
				throw std::runtime_error("Copy size exceeds buffer size.");
			}

			VkCommandBufferAllocateInfo allocInfo{};
			allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
			allocInfo.commandPool = cmd.getCommandPool();
			allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
			allocInfo.commandBufferCount = 1;

			VkCommandBuffer commandBuffer;
			VkResult result = vkAllocateCommandBuffers(logicalDevice.getLogicalDevice(), &allocInfo, &commandBuffer);

			VkCommandBufferBeginInfo beginInfo{};
			beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
			beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

			result = vkBeginCommandBuffer(commandBuffer, &beginInfo);
			if (result != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to begin command buffer for buffer copy");
			}

			VkBufferCopy copyRegion{};
			copyRegion.srcOffset = srcOffset; // Optional
			copyRegion.dstOffset = dstOffset; // Optional

			copyRegion.size = size;

			vkCmdCopyBuffer(commandBuffer, srcBuffer->getBuffer(), m_buffer, 1, &copyRegion);
			vkEndCommandBuffer(commandBuffer);

			VkSubmitInfo submitInfo{};
			submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
			submitInfo.commandBufferCount = 1;
			submitInfo.pCommandBuffers = &commandBuffer;
			result = vkQueueSubmit(logicalDevice.getGraphicsQueue(), 1, &submitInfo, VK_NULL_HANDLE);
			if(result != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to submit command buffer for buffer copy");
			}
			result = vkQueueWaitIdle(logicalDevice.getGraphicsQueue());
			if (result != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to wait for queue idle after buffer copy");
			}

			vkFreeCommandBuffers(logicalDevice.getLogicalDevice(), cmd.getCommandPool(), 1, &commandBuffer); // Free the command buffer after use


		}

	}
}
