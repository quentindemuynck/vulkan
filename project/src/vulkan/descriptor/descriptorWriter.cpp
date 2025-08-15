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
			uint32_t imgIdx = 0, bufIdx = 0;

			for (auto& w : m_writes)
			{
				w.dstSet = descriptorSet;

				switch (w.descriptorType)
				{
				case VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER:
					w.pImageInfo = &m_images[imgIdx++];
					break;
				case VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER:
				case VK_DESCRIPTOR_TYPE_STORAGE_BUFFER:
					w.pBufferInfo = &m_buffers[bufIdx++];
					break;
				default:
					break;
				}
			}

			vkUpdateDescriptorSets(m_deviceManager->getLogicalDevice(),
				static_cast<uint32_t>(m_writes.size()),
				m_writes.data(), 0, nullptr);

			m_writes.clear();
			m_buffers.clear();
			m_images.clear();
		}

		void DescriptorWriter::writeBuffer(uint32_t binding, helper::Buffer& buffer, VkDeviceSize offset,
			VkDeviceSize range)
		{
			m_buffers.push_back({});
			VkDescriptorBufferInfo& bi = m_buffers.back();
			bi.buffer = buffer.getBuffer();
			bi.offset = offset;
			bi.range = range;

			VkWriteDescriptorSet w{};
			w.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			w.dstSet = VK_NULL_HANDLE;         
			w.dstBinding = binding;
			w.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
			w.descriptorCount = 1;
			w.pBufferInfo = nullptr;             
			m_writes.push_back(w);
		}

		void DescriptorWriter::writeImage(uint32_t binding, helper::Image& image, VkSampler sampler)
		{
			m_images.push_back({});
			VkDescriptorImageInfo& ii = m_images.back();
			ii.imageView = image.getImageView();
			ii.sampler = sampler;
			ii.imageLayout = image.getImageLayout();

			VkWriteDescriptorSet w{};
			w.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			w.dstSet = VK_NULL_HANDLE;          
			w.dstBinding = binding;
			w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			w.descriptorCount = 1;
			w.pImageInfo = nullptr;              
			m_writes.push_back(w);
		}

		void DescriptorWriter::writeImage(uint32_t binding, helper::Image& image, VkSampler sampler,
			VkImageLayout layout)
		{
			m_images.push_back({});
			VkDescriptorImageInfo& ii = m_images.back();
			ii.imageView = image.getImageView();
			ii.sampler = sampler;
			ii.imageLayout = layout;

			VkWriteDescriptorSet w{};
			w.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			w.dstSet = VK_NULL_HANDLE;
			w.dstBinding = binding;
			w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			w.descriptorCount = 1;
			w.pImageInfo = nullptr;
			m_writes.push_back(w);
		}
	}
}