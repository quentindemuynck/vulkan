#pragma once
#include <cstdint>

#include "descriptorStructs.h"
#include "buffer.h"
#include "descriptorSetLayout.h"
#include "vulkan/vulkan.h"
#include "image.h"

namespace QVR
{
	namespace descriptors
	{
		class DescriptorWriter final
		{
		public:
			DescriptorWriter(const DescriptorSetLayout& layout , LogicalDeviceManager* device, util::VulkanLimits limits = {});
			DescriptorWriter(const DescriptorWriter&) = delete;
			DescriptorWriter(DescriptorWriter&&) = delete;
			DescriptorWriter& operator=(const DescriptorWriter&) = delete;
			DescriptorWriter& operator=(DescriptorWriter&&) = delete;
			void update(VkDescriptorSet descriptorSet, const SetlayoutDescription& layoutDesc);

			void writeBuffer(uint32_t binding, helper::Buffer& buffer, VkDeviceSize offset, VkDeviceSize range, VkDescriptorType type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER);
			void writeImage(uint32_t binding, helper::Image& image, VkSampler sampler);
			void writeImage(uint32_t binding, helper::Image& image, VkSampler sampler, VkImageLayout layout);

		private:

			std::vector<VkWriteDescriptorSet> m_writes;
			std::vector<VkDescriptorBufferInfo> m_buffers;
			std::vector<VkDescriptorImageInfo>  m_images;

			const DescriptorSetLayout& m_layout;
			LogicalDeviceManager* m_deviceManager{ nullptr };
			util::VulkanLimits m_limits{};
		};
	}
}
