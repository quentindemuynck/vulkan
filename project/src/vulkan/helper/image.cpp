#include "image.h"

namespace QVR
{
	namespace helper
	{


		Image::Image(VulkanContext* context, ImageType type, ImageUsageFlags usage, glm::vec2 size, bool hdr)
			: m_context(context), m_type(type), m_usageFlags(usage), m_size(size), m_hdr(hdr)
		{
			VkImageCreateInfo imageInfo{};
			imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
			imageInfo.imageType = toVkImageType(type);
			imageInfo.extent.width = static_cast<uint32_t>(size.x);
			imageInfo.extent.height = static_cast<uint32_t>(size.y);
			imageInfo.extent.depth = 1;
			imageInfo.mipLevels = 1;
			imageInfo.arrayLayers = 1;

			imageInfo.format = chooseFormat(type, hdr);
			imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
			imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
			imageInfo.usage = toVkUsage(usage);
			imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
			imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
			imageInfo.flags = 0;

			VmaAllocationCreateInfo allocInfo{};
			allocInfo.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
			allocInfo.flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT;
			allocInfo.requiredFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;

			if (vmaCreateImage(m_context->getDeviceAllocator()->getAllocator(), &imageInfo, &allocInfo, &m_image, &m_allocation, &m_allocationInfo) != VK_SUCCESS)
			{
				throw std::runtime_error("failed to allocate image memory!");
			}

			m_format = imageInfo.format;

			m_context->getDeletionQueue().push([this]()
				{
					destroy();
					if (m_allocation != VK_NULL_HANDLE)
					{
						m_context->getDeviceAllocator()->freeMemory(m_allocation);
						m_allocation = VK_NULL_HANDLE;
					}
				});
		}

		void Image::transitionImageLayout(VkImageLayout newLayout)
		{
			if (m_imageLayout == newLayout)
				return;
			VkCommandBuffer cmd = m_context->getCommandPool()->beginSingleUse();
			VkImageMemoryBarrier barrier{};
			barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
			barrier.oldLayout = m_imageLayout;
			barrier.newLayout = newLayout;
			barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
			barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
			barrier.image = m_image;
			barrier.subresourceRange.aspectMask = toVkAspectFlags(m_type);
			barrier.srcAccessMask = 0; //TODO
			barrier.dstAccessMask = 0; //TODO

			barrier.subresourceRange.baseMipLevel = 0;
			barrier.subresourceRange.levelCount = 1;
			barrier.subresourceRange.baseArrayLayer = 0;
			barrier.subresourceRange.layerCount = 1;
	
			VkPipelineStageFlags srcStage, dstStage;
			if (m_imageLayout == VK_IMAGE_LAYOUT_UNDEFINED && newLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL)
			{
				srcStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
				dstStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
			}
			else if (m_imageLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL && newLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
			{
				srcStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
				dstStage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
			}
			else
			{
				throw std::runtime_error("Unsupported layout transition!");
			}
			vkCmdPipelineBarrier(cmd, srcStage, dstStage, 0, 0, nullptr, 0, nullptr, 1, &barrier);
			m_imageLayout = newLayout;
			m_context->getCommandPool()->endSingleUse(cmd, m_context->getLogicalDeviceManager()->getGraphicsQueue());
		}

		void Image::copyFromBuffer(Buffer* buffer)
		{
			if (!buffer || buffer->getBuffer() == VK_NULL_HANDLE)
			{
				throw std::runtime_error("Buffer is not initialized.");
			}
			VkCommandBuffer cmd = m_context->getCommandPool()->beginSingleUse();
			VkBufferImageCopy region{};
			region.bufferOffset = 0;
			region.bufferRowLength = 0;
			region.bufferImageHeight = 0;
			region.imageSubresource.aspectMask = toVkAspectFlags(m_type);
			region.imageSubresource.mipLevel = 0;
			region.imageSubresource.baseArrayLayer = 0;
			region.imageSubresource.layerCount = 1;
			region.imageOffset = { 0, 0, 0 };
			region.imageExtent.width = static_cast<uint32_t>(m_size.x);
			region.imageExtent.height = static_cast<uint32_t>(m_size.y);
			region.imageExtent.depth = 1;
			vkCmdCopyBufferToImage(cmd, buffer->getBuffer(), m_image, m_imageLayout, 1, &region);
			m_context->getCommandPool()->endSingleUse(cmd, m_context->getLogicalDeviceManager()->getGraphicsQueue());
		}

		void Image::createView()
		{
			VkImageViewCreateInfo viewInfo{};
			viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
			viewInfo.image = m_image;
			viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
			viewInfo.format = m_format;
			viewInfo.subresourceRange.aspectMask = toVkAspectFlags(m_type);
			viewInfo.subresourceRange.baseMipLevel = 0;
			viewInfo.subresourceRange.levelCount = 1;
			viewInfo.subresourceRange.baseArrayLayer = 0;
			viewInfo.subresourceRange.layerCount = 1;

			if (vkCreateImageView(m_context->getLogicalDeviceManager()->getLogicalDevice(), &viewInfo, nullptr, &m_imageView) != VK_SUCCESS) {
				throw std::runtime_error("failed to create image view!");
			}
		}

		void Image::destroy()
		{
			if (m_image != VK_NULL_HANDLE)
			{
				vkDestroyImage(m_context->getLogicalDeviceManager()->getLogicalDevice(), m_image, nullptr);
				m_image = VK_NULL_HANDLE;
			}
			if (m_imageView != VK_NULL_HANDLE)
			{
				vkDestroyImageView(m_context->getLogicalDeviceManager()->getLogicalDevice(), m_imageView, nullptr);
				m_imageView = VK_NULL_HANDLE;
			}
		}
	}
}
