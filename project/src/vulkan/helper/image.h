#pragma once
#include <vulkan/vulkan_core.h>
#include <array>

#include "buffer.h"
#include "swapChain.h"
#include "vulkanContext.h"

namespace QVR
{
	namespace helper
	{
		enum class ImageType
		{
			Color,
			Depth,
			SwapChainImage,
			StorageImage,
			TransferSourceImage,
			TransferDestinationImage,
			OneDimentional,
			CubeMap
		};
		enum class ImageUsageFlags
		{
			ColorAttachment = 1 << 0,
			DepthStencilAttachment = 1 << 1,
			Sampled = 1 << 2,
			Storage = 1 << 3,
			TransferSource = 1 << 4,
			TransferDestination = 1 << 5
		};

		inline ImageUsageFlags operator|(ImageUsageFlags a, ImageUsageFlags b) {
			return static_cast<ImageUsageFlags>(static_cast<int>(a) | static_cast<int>(b));
		}
		inline ImageUsageFlags operator&(ImageUsageFlags a, ImageUsageFlags b) {
			return static_cast<ImageUsageFlags>(static_cast<int>(a) & static_cast<int>(b));
		}
		inline ImageUsageFlags& operator|=(ImageUsageFlags& a, ImageUsageFlags b) {
			a = a | b; return a;
		}

		inline VkImageType toVkImageType(ImageType type)
		{
			switch (type)
			{
			case ImageType::Color:
			case ImageType::Depth:
			case ImageType::SwapChainImage:
			case ImageType::StorageImage:
			case ImageType::TransferSourceImage:
			case ImageType::TransferDestinationImage:
			case ImageType::CubeMap:
				return VK_IMAGE_TYPE_2D;
			case ImageType::OneDimentional:
				return VK_IMAGE_TYPE_1D;
			default:
				throw std::runtime_error("Unsupported image type");
			}
		}

		inline VkFormat chooseFormat(ImageType type, bool hdr)
		{
			switch (type) {
			case ImageType::Depth:
				return VK_FORMAT_D32_SFLOAT;
			case ImageType::StorageImage:
				return hdr ? VK_FORMAT_R16G16B16A16_SFLOAT : VK_FORMAT_R32G32B32A32_SFLOAT;
			case ImageType::TransferSourceImage:
			case ImageType::TransferDestinationImage:
			case ImageType::Color:
			case ImageType::SwapChainImage:
			case ImageType::CubeMap:
				return hdr ? VK_FORMAT_R32G32B32A32_SFLOAT : VK_FORMAT_R8G8B8A8_SRGB;
			default:
				throw std::runtime_error("Unsupported image type for format");
			}
		}

		inline VkImageUsageFlags toVkUsage(ImageUsageFlags flags)
		{
			VkImageUsageFlags u = 0;

			if (static_cast<int>(flags & ImageUsageFlags::ColorAttachment))
				u |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

			if (static_cast<int>(flags & ImageUsageFlags::DepthStencilAttachment))
				u |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;

			if (static_cast<int>(flags & ImageUsageFlags::Sampled))
				u |= VK_IMAGE_USAGE_SAMPLED_BIT;

			if (static_cast<int>(flags & ImageUsageFlags::Storage))
				u |= VK_IMAGE_USAGE_STORAGE_BIT;

			if (static_cast<int>(flags & ImageUsageFlags::TransferSource))
				u |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT;

			if (static_cast<int>(flags & ImageUsageFlags::TransferDestination))
				u |= VK_IMAGE_USAGE_TRANSFER_DST_BIT;

			return u;
		}

		inline VkImageAspectFlags toVkAspectFlags(ImageType type)
		{
			switch (type)
			{
			case ImageType::Color:
			case ImageType::SwapChainImage:
			case ImageType::StorageImage:
			case ImageType::TransferSourceImage:
			case ImageType::TransferDestinationImage:
			case ImageType::CubeMap:
				return VK_IMAGE_ASPECT_COLOR_BIT;
			case ImageType::Depth:
				return VK_IMAGE_ASPECT_DEPTH_BIT;
			default:
				throw std::runtime_error("Unsupported image type for aspect flags");
			}
		}

		class Image final
		{
		public:
			Image(VulkanContext* context, ImageType type, ImageUsageFlags usage, glm::vec2 size, bool hdr = false, VkFormat formatOverride = VK_FORMAT_UNDEFINED,
				VkComponentMapping swizzle = {
					VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY,
					VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY });
			Image(DeviceAllocator* allocator, CommandPool* commandPool, util::DeletionQueue& deletionQueue, LogicalDeviceManager* logicalDeviceManager, ImageType type, ImageUsageFlags usage, glm::vec2 size, bool hdr = false, VkFormat formatOverride = VK_FORMAT_UNDEFINED,
				VkComponentMapping swizzle = {
					VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY,
					VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY });

			~Image() = default;
			Image(const Image&) = delete;
			Image& operator=(const Image&) = delete;
			Image(Image&&) = delete;
			Image& operator=(Image&&) = delete;
			VkImage getImage() const { return m_image; }
			VkImageView getImageView() const { return m_imageView; }
			VkImageView getFaceImageView(uint32_t face) const {
				return (m_isCube && face < 6) ? m_faceViews[face] : VK_NULL_HANDLE;
			}
			VkFormat getFormat() const { return m_format; }
			ImageType getType() const { return m_type; }
			ImageUsageFlags getUsageFlags() const { return m_usageFlags; }
			VkImageLayout getImageLayout() const { return m_imageLayout; }
			uint32_t getArrayLayers() const { return m_arrayLayers; }
			bool isCube() const { return m_isCube; }

			void transitionImageLayout(VkImageLayout newLayout);

			void cmdTransition(VkCommandBuffer cmd, VkImageLayout newLayout);
			void cmdBarrier(VkCommandBuffer cmd,
				VkImageLayout oldLayout, VkImageLayout newLayout,
				VkPipelineStageFlags srcStage, VkPipelineStageFlags dstStage,
				VkAccessFlags srcAccess, VkAccessFlags dstAccess);
			// 
			void cmdBarrierLayers(VkCommandBuffer cmd,
				VkImageLayout oldLayout, VkImageLayout newLayout,
				VkPipelineStageFlags srcStage, VkPipelineStageFlags dstStage,
				VkAccessFlags srcAccess, VkAccessFlags dstAccess,
				uint32_t baseArrayLayer, uint32_t layerCount);

			void copyFromBuffer(Buffer* buffer);

			// Cube helpers
			void copyFromBufferFace(Buffer* buffer, uint32_t face, VkDeviceSize offset = 0);
			void copyFromBufferAllFaces(Buffer* buffer, VkDeviceSize faceStride);

			void createView();
			void createFaceViews(); // only for cubes
			void recreateView();
			void recreate(glm::uvec2 newSize,
				VkFormat formatOverride = VK_FORMAT_UNDEFINED,
				VkComponentMapping swizzle = {
					VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY,
					VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY });

			void destroyImageAndAllocNow();


		private:

			static int m_count;
			void createImageAndAlloc(VkFormat formatOverride, VkComponentMapping swizzle);

			VkImage m_image{ VK_NULL_HANDLE };
			VkImageView m_imageView{ VK_NULL_HANDLE };
			std::array<VkImageView, 6> m_faceViews{
				VK_NULL_HANDLE, VK_NULL_HANDLE, VK_NULL_HANDLE,
				VK_NULL_HANDLE, VK_NULL_HANDLE, VK_NULL_HANDLE
			};
			VkFormat m_format{ VK_FORMAT_UNDEFINED };
			ImageType m_type{ ImageType::Color };
			ImageUsageFlags m_usageFlags{ ImageUsageFlags::ColorAttachment };

			VmaAllocation m_allocation{ VK_NULL_HANDLE };
			VmaAllocationInfo m_allocationInfo{};


			VkImageLayout m_imageLayout{ VK_IMAGE_LAYOUT_UNDEFINED };
			glm::vec2 m_size{ 0.0f, 0.0f };
			bool m_hdr{ false };
			uint32_t m_arrayLayers{1};
			bool m_isCube{false};
			bool m_isEquirect{ false };

			//Usage
			DeviceAllocator* m_allocator{ nullptr };
			CommandPool* m_commandPool{ nullptr };
			util::DeletionQueue& m_deletionQueue;
			LogicalDeviceManager* m_deviceManager{ nullptr };

			VkComponentMapping m_swizzle{
			VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY,
			VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY };
		};
	}
}
