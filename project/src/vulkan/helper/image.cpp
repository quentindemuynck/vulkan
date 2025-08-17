#include "image.h"

namespace 
{
	static void chooseStagesAndAccess(VkImageLayout oldL, VkImageLayout newL, QVR::helper::ImageType type,
		VkPipelineStageFlags& srcStage, VkPipelineStageFlags& dstStage,
		VkAccessFlags& srcAccess, VkAccessFlags& dstAccess)
	{
		srcStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;  dstStage = VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT;
		srcAccess = 0;                                  dstAccess = 0;

		const bool isDepth = (type == QVR::helper::ImageType::Depth);

		if (oldL == VK_IMAGE_LAYOUT_UNDEFINED && newL == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL) {
			srcStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
			dstStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
			srcAccess = 0;
			dstAccess = VK_ACCESS_TRANSFER_WRITE_BIT;
			return;
		}
		if (oldL == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL && newL == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) {
			srcStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
			dstStage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
			srcAccess = VK_ACCESS_TRANSFER_WRITE_BIT;
			dstAccess = VK_ACCESS_SHADER_READ_BIT;
			return;
		}
		if (oldL == VK_IMAGE_LAYOUT_UNDEFINED && newL == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL) {
			srcStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
			dstStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
			srcAccess = 0;
			dstAccess = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
			return;
		}
		if (oldL == VK_IMAGE_LAYOUT_UNDEFINED &&
			(newL == VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL || newL == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL)) {
			srcStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
			// Depth happens in early/late fragment tests
			dstStage = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
			srcAccess = 0;
			dstAccess = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
			return;
		}
		if (oldL == VK_IMAGE_LAYOUT_PRESENT_SRC_KHR && newL == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL) {
			srcStage = VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT;
			dstStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
			srcAccess = 0;
			dstAccess = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
			return;
		}
		if (oldL == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL && newL == VK_IMAGE_LAYOUT_PRESENT_SRC_KHR) {
			srcStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
			dstStage = VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT;
			srcAccess = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
			dstAccess = 0;
			return;
		}

		if (oldL == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL &&
			newL == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) {
			srcStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
			dstStage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
			srcAccess = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
			dstAccess = VK_ACCESS_SHADER_READ_BIT;
			return;
		}

		if (oldL == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL &&
			newL == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL) {
			srcStage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
			dstStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
			srcAccess = VK_ACCESS_SHADER_READ_BIT;
			dstAccess = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
			return;
		}

		if ((oldL == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL ||
			oldL == VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL) &&
			(newL == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL ||
				newL == VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL))
		{
			// Writes happen in (early/late) fragment tests; sampling in fragment shader
			srcStage = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
			dstStage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
			srcAccess = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT; // also covers reads from the attachment
			dstAccess = VK_ACCESS_SHADER_READ_BIT;
			return;
		}

		if ((oldL == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL ||
			oldL == VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL) &&
			(newL == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL ||
				newL == VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL))
		{
			srcStage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
			dstStage = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
			srcAccess = VK_ACCESS_SHADER_READ_BIT;
			// We intend to write depth in the next render pass
			dstAccess = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
			return;
		}

		if ((oldL == VK_IMAGE_LAYOUT_UNDEFINED ||
			oldL == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL ||
			oldL == VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL) &&
			(newL == VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL))
		{
			srcStage = (oldL == VK_IMAGE_LAYOUT_UNDEFINED)
				? VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT
				: VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
			dstStage = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
			srcAccess = (oldL == VK_IMAGE_LAYOUT_UNDEFINED)
				? 0
				: VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
			dstAccess = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
			return;
		}

		srcStage = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
		dstStage = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
		srcAccess = 0;
		dstAccess = 0;
	}
}

int QVR::helper::Image::m_count = 0;


namespace QVR
{
	namespace helper
	{

		Image::Image(VulkanContext* context, ImageType type, ImageUsageFlags usage, glm::vec2 size, bool hdr, VkFormat formatOverride,
			VkComponentMapping swizzle)
			: Image(context->getDeviceAllocator(), context->getCommandPool(), context->getDeletionQueue(),context->getLogicalDeviceManager(), type, usage, size, hdr, formatOverride, swizzle)
		{
		
		}

		Image::Image(DeviceAllocator* allocator, CommandPool* commandPool, util::DeletionQueue& deletionQueue,
			LogicalDeviceManager* logicalDeviceManager, ImageType type, ImageUsageFlags usage, glm::vec2 size, bool hdr, VkFormat formatOverride,
			VkComponentMapping swizzle)
			: m_allocator(allocator), m_commandPool(commandPool), m_deletionQueue(deletionQueue), m_deviceManager(logicalDeviceManager), m_type(type), m_usageFlags(usage), m_size(size), m_hdr(hdr)
		{
			m_isCube = (m_type == ImageType::CubeMap);
			m_arrayLayers = m_isCube ? 6u : 1u;

			m_count++;
			std::cout << "image created with count :  " << m_count  << std::endl;

			VkImageCreateInfo imageInfo{};
			imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
			imageInfo.imageType = toVkImageType(type);
			imageInfo.extent.width = static_cast<uint32_t>(size.x);
			imageInfo.extent.height = static_cast<uint32_t>(size.y);
			imageInfo.extent.depth = 1;
			imageInfo.mipLevels = 1;
			imageInfo.arrayLayers = m_arrayLayers;

			imageInfo.format = (formatOverride == VK_FORMAT_UNDEFINED)
				? chooseFormat(type, hdr)
				: formatOverride;
			imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
			imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
			imageInfo.usage = toVkUsage(usage);
			imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
			imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
			imageInfo.flags = m_isCube ? VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT : 0;

			VmaAllocationCreateInfo allocInfo{};
			allocInfo.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
			allocInfo.flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT;
			allocInfo.requiredFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;

			if (vmaCreateImage(m_allocator->getAllocator(), &imageInfo, &allocInfo, &m_image, &m_allocation, &m_allocationInfo) != VK_SUCCESS)
			{
				throw std::runtime_error("failed to allocate image memory!");
			}

			m_format = imageInfo.format;
			m_swizzle = swizzle;
		}

		void Image::transitionImageLayout(VkImageLayout newLayout)
		{
			if (m_imageLayout == newLayout)
				return;
			VkCommandBuffer cmd = m_commandPool->beginSingleUse();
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
			barrier.subresourceRange.layerCount = m_arrayLayers;
	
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
			m_commandPool->endSingleUse(cmd, m_deviceManager->getGraphicsQueue());
		}

		void Image::cmdTransition(VkCommandBuffer cmd, VkImageLayout newLayout)
		{
			VkPipelineStageFlags srcStage, dstStage;
			VkAccessFlags srcAccess, dstAccess;
			chooseStagesAndAccess(m_imageLayout, newLayout, m_type, srcStage, dstStage, srcAccess, dstAccess);
			cmdBarrier(cmd, m_imageLayout, newLayout, srcStage, dstStage, srcAccess, dstAccess);
		}

		void Image::cmdBarrier(VkCommandBuffer cmd, VkImageLayout oldLayout, VkImageLayout newLayout,
			VkPipelineStageFlags srcStage, VkPipelineStageFlags dstStage, VkAccessFlags srcAccess,
			VkAccessFlags dstAccess)
		{
			if (oldLayout == newLayout) return;

			VkImageMemoryBarrier barrier{};
			barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
			barrier.oldLayout = oldLayout;
			barrier.newLayout = newLayout;
			barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
			barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
			barrier.image = m_image;
			barrier.subresourceRange.aspectMask = toVkAspectFlags(m_type);
			barrier.subresourceRange.baseMipLevel = 0;
			barrier.subresourceRange.levelCount = 1;
			barrier.subresourceRange.baseArrayLayer = 0;
			barrier.subresourceRange.layerCount = m_arrayLayers;
			barrier.srcAccessMask = srcAccess;
			barrier.dstAccessMask = dstAccess;

			vkCmdPipelineBarrier(cmd, srcStage, dstStage, 0, 0, nullptr, 0, nullptr, 1, &barrier);
			m_imageLayout = newLayout;
		}

		void Image::cmdBarrierLayers(VkCommandBuffer cmd,
			VkImageLayout oldLayout, VkImageLayout newLayout,
			VkPipelineStageFlags srcStage, VkPipelineStageFlags dstStage,
			VkAccessFlags srcAccess, VkAccessFlags dstAccess,
			uint32_t baseArrayLayer, uint32_t layerCount)
		{
			if (oldLayout == newLayout) return;

			VkImageMemoryBarrier barrier{};
			barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
			barrier.oldLayout = oldLayout;
			barrier.newLayout = newLayout;
			barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
			barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
			barrier.image = m_image;
			barrier.subresourceRange.aspectMask = toVkAspectFlags(m_type);
			barrier.subresourceRange.baseMipLevel = 0;
			barrier.subresourceRange.levelCount = 1;
			barrier.subresourceRange.baseArrayLayer = baseArrayLayer;
			barrier.subresourceRange.layerCount = layerCount;
			barrier.srcAccessMask = srcAccess;
			barrier.dstAccessMask = dstAccess;

			vkCmdPipelineBarrier(cmd, srcStage, dstStage, 0, 0, nullptr, 0, nullptr, 1, &barrier);
			m_imageLayout = newLayout; // global layout tracking
		}

		void Image::copyFromBuffer(Buffer* buffer)
		{
			if (!buffer || buffer->getBuffer() == VK_NULL_HANDLE)
			{
				throw std::runtime_error("Buffer is not initialized.");
			}
			VkCommandBuffer cmd = m_commandPool->beginSingleUse();
			VkBufferImageCopy region{};
			region.bufferOffset = 0;
			region.bufferRowLength = 0;
			region.bufferImageHeight = 0;
			region.imageSubresource.aspectMask = toVkAspectFlags(m_type);
			region.imageSubresource.mipLevel = 0;
			region.imageSubresource.baseArrayLayer = 0;
			region.imageSubresource.layerCount = m_arrayLayers;
			region.imageOffset = { 0, 0, 0 };
			region.imageExtent.width = static_cast<uint32_t>(m_size.x);
			region.imageExtent.height = static_cast<uint32_t>(m_size.y);
			region.imageExtent.depth = 1;
			vkCmdCopyBufferToImage(cmd, buffer->getBuffer(), m_image, m_imageLayout, 1, &region);
			m_commandPool->endSingleUse(cmd, m_deviceManager->getGraphicsQueue());
		}

		void Image::copyFromBufferFace(Buffer* buffer, uint32_t face, VkDeviceSize offset)
		{
			if (!m_isCube) throw std::runtime_error("copyFromBufferFace only valid for cube maps");
			if (!buffer || buffer->getBuffer() == VK_NULL_HANDLE)
				throw std::runtime_error("Buffer is not initialized.");
			if (face >= 6) throw std::runtime_error("Cube face index out of range");

			VkCommandBuffer cmd = m_commandPool->beginSingleUse();
			VkBufferImageCopy r{};
			r.bufferOffset = offset;
			r.bufferRowLength = 0;
			r.bufferImageHeight = 0;
			r.imageSubresource.aspectMask = toVkAspectFlags(m_type);
			r.imageSubresource.mipLevel = 0;
			r.imageSubresource.baseArrayLayer = face;
			r.imageSubresource.layerCount = 1;
			r.imageOffset = { 0, 0, 0 };
			r.imageExtent.width = static_cast<uint32_t>(m_size.x);
			r.imageExtent.height = static_cast<uint32_t>(m_size.y);
			r.imageExtent.depth = 1;
			vkCmdCopyBufferToImage(cmd, buffer->getBuffer(), m_image, m_imageLayout, 1, &r);
			m_commandPool->endSingleUse(cmd, m_deviceManager->getGraphicsQueue());
		}

		void Image::copyFromBufferAllFaces(Buffer* buffer, VkDeviceSize faceStride)
		{
			if (!m_isCube) throw std::runtime_error("copyFromBufferAllFaces only valid for cube maps");
			if (!buffer || buffer->getBuffer() == VK_NULL_HANDLE)
				throw std::runtime_error("Buffer is not initialized.");

			VkCommandBuffer cmd = m_commandPool->beginSingleUse();
			VkBufferImageCopy regions[6]{};
			for (uint32_t i = 0; i < 6; ++i) {
				auto& r = regions[i];
				r.bufferOffset = faceStride * i;
				r.bufferRowLength = 0;
				r.bufferImageHeight = 0;
				r.imageSubresource.aspectMask = toVkAspectFlags(m_type);
				r.imageSubresource.mipLevel = 0;
				r.imageSubresource.baseArrayLayer = i;
				r.imageSubresource.layerCount = 1;
				r.imageOffset = { 0, 0, 0 };
				r.imageExtent.width = static_cast<uint32_t>(m_size.x);
				r.imageExtent.height = static_cast<uint32_t>(m_size.y);
				r.imageExtent.depth = 1;
			}
			vkCmdCopyBufferToImage(cmd, buffer->getBuffer(), m_image, m_imageLayout, 6, regions);
			m_commandPool->endSingleUse(cmd, m_deviceManager->getGraphicsQueue());
		}

		void Image::createView()
		{
			VkImageViewCreateInfo viewInfo{};
			viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
			viewInfo.image = m_image;
			viewInfo.viewType = m_isCube ? VK_IMAGE_VIEW_TYPE_CUBE : VK_IMAGE_VIEW_TYPE_2D;
			viewInfo.format = m_format;
			viewInfo.subresourceRange.aspectMask = toVkAspectFlags(m_type);
			viewInfo.subresourceRange.baseMipLevel = 0;
			viewInfo.subresourceRange.levelCount = 1;
			viewInfo.subresourceRange.baseArrayLayer = 0;
			viewInfo.subresourceRange.layerCount = m_arrayLayers;
			viewInfo.components = m_swizzle;

			if (vkCreateImageView(m_deviceManager->getLogicalDevice(), &viewInfo, nullptr, &m_imageView) != VK_SUCCESS) {
				throw std::runtime_error("failed to create image view!");
			}

			auto device = m_deviceManager->getLogicalDevice();
			auto imageView = m_imageView;
		}

		void Image::createFaceViews()
		{
			if (!m_isCube) return;
			VkImageViewCreateInfo v{};
			v.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
			v.image = m_image;
			v.viewType = VK_IMAGE_VIEW_TYPE_2D;
			v.format = m_format;
			v.subresourceRange.aspectMask = toVkAspectFlags(m_type);
			v.subresourceRange.baseMipLevel = 0;
			v.subresourceRange.levelCount = 1;
			v.subresourceRange.layerCount = 1;
			v.components = m_swizzle;

			for (uint32_t i = 0; i < 6; ++i) {
				v.subresourceRange.baseArrayLayer = i;
				if (vkCreateImageView(m_deviceManager->getLogicalDevice(), &v, nullptr, &m_faceViews[i]) != VK_SUCCESS) {
					throw std::runtime_error("failed to create cube face image view!");
				}
			}
		}

		void Image::recreateView()
		{
			if (m_imageView != VK_NULL_HANDLE) {
				vkDestroyImageView(m_deviceManager->getLogicalDevice(), m_imageView, nullptr);
				m_imageView = VK_NULL_HANDLE;
			}
			for (auto& fv : m_faceViews) {
				if (fv != VK_NULL_HANDLE) {
					vkDestroyImageView(m_deviceManager->getLogicalDevice(), fv, nullptr);
					fv = VK_NULL_HANDLE;
				}
			}
			createView();
			createFaceViews();
		}

		void Image::recreate(glm::uvec2 newSize, VkFormat formatOverride, VkComponentMapping swizzle)
		{
			vkDeviceWaitIdle(m_deviceManager->getLogicalDevice());

			destroyImageAndAllocNow();

			m_size = { static_cast<float>(newSize.x), static_cast<float>(newSize.y) };
			m_swizzle = swizzle;

			createImageAndAlloc(formatOverride, swizzle);
			createView();
			createFaceViews();

			auto device = m_deviceManager->getLogicalDevice();
			auto alloc = m_allocation;
			auto image = m_image;
			auto allocatorr = m_allocator->getAllocator();
		}


		void Image::createImageAndAlloc(VkFormat formatOverride, VkComponentMapping swizzle)
		{
			VkImageCreateInfo imageInfo{};
			imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
			imageInfo.imageType = toVkImageType(m_type);
			imageInfo.extent.width = static_cast<uint32_t>(m_size.x);
			imageInfo.extent.height = static_cast<uint32_t>(m_size.y);
			imageInfo.extent.depth = 1;
			imageInfo.mipLevels = 1;
			imageInfo.arrayLayers = m_arrayLayers;
			imageInfo.format = (formatOverride == VK_FORMAT_UNDEFINED) ? chooseFormat(m_type, m_hdr) : formatOverride;
			imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
			imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
			imageInfo.usage = toVkUsage(m_usageFlags);
			imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
			imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
			imageInfo.flags = m_isCube ? VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT : 0;

			VmaAllocationCreateInfo allocInfo{};
			allocInfo.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
			allocInfo.flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT;
			allocInfo.requiredFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;

			if (vmaCreateImage(m_allocator->getAllocator(), &imageInfo, &allocInfo,
				&m_image, &m_allocation, &m_allocationInfo) != VK_SUCCESS) {
				throw std::runtime_error("failed to allocate image memory!");
			}

			m_format = imageInfo.format;
			m_swizzle = swizzle;
			m_imageLayout = VK_IMAGE_LAYOUT_UNDEFINED; // important on recreate
		}

		void Image::destroyImageAndAllocNow()
		{
			auto device = m_deviceManager->getLogicalDevice();
			auto allocator = m_allocator->getAllocator();

			if (m_imageView != VK_NULL_HANDLE) {
				vkDestroyImageView(device, m_imageView, nullptr);
				m_imageView = VK_NULL_HANDLE;
			}
			for (auto& fv : m_faceViews) {
				if (fv != VK_NULL_HANDLE) {
					vkDestroyImageView(device, fv, nullptr);
					fv = VK_NULL_HANDLE;
				}
			}
			if (m_image != VK_NULL_HANDLE) {
				vmaDestroyImage(allocator, m_image, m_allocation);
				m_image = VK_NULL_HANDLE;
				m_allocation = VK_NULL_HANDLE;
				m_allocationInfo = {};

				m_count--;
			}

			std::cout << "images: count: " << m_count << " after destroy" << std::endl;
		}
	}
}
