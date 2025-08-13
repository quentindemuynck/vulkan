#include "descriptorWriter.h"

namespace QVR
{
	namespace descriptors
	{
		DescriptorWriter::DescriptorWriter(const DescriptorSetLayout& layout, LogicalDeviceManager* device,
			util::VulkanLimits limits)
			: m_layout(layout), m_deviceManager(device), m_limits(limits)
		{
		}

		void DescriptorWriter::update(VkDescriptorSet descriptorSet, const SetlayoutDescription& layoutDesc)
		{
			for (auto& write : m_writes)
			{
				write.dstSet = descriptorSet; // Set the destination set for each write
			}
			vkUpdateDescriptorSets(m_deviceManager->getLogicalDevice(), static_cast<uint32_t>(m_writes.size()),
				m_writes.data(), 0, nullptr);
			m_writes.clear();
			m_buffers.clear();
			m_images.clear();
		}

		void DescriptorWriter::writeBuffer(uint32_t binding, helper::Buffer& buffer, VkDeviceSize offset,
			VkDeviceSize range)
		{
			VkDescriptorBufferInfo bufferInfo{};
			bufferInfo.buffer = buffer.getBuffer();
			bufferInfo.offset = offset;
			bufferInfo.range = range;
			VkWriteDescriptorSet write{};
			write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			write.dstSet = VK_NULL_HANDLE; // This will be set later
			write.dstBinding = binding;
			write.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
			write.descriptorCount = 1;
			write.pBufferInfo = &bufferInfo;
			m_writes.push_back(write);
			m_buffers.push_back(bufferInfo);
		}

		void DescriptorWriter::writeImage(uint32_t binding, helper::Image& image, VkSampler sampler)
		{
			m_images.emplace_back();                        
			VkDescriptorImageInfo& imageInfo = m_images.back();
			imageInfo.imageView = image.getImageView();
			imageInfo.sampler = sampler;
			imageInfo.imageLayout = image.getImageLayout();

			VkWriteDescriptorSet write{};
			write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			write.dstSet = VK_NULL_HANDLE;         // set later in update()
			write.dstBinding = binding;
			write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			write.descriptorCount = 1;
			write.pImageInfo = &imageInfo;             
			m_writes.push_back(write);
		}
	}
}