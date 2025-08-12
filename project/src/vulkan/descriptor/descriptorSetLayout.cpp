#include "descriptorSetLayout.h"

#include <iostream>
#include <stdexcept>

namespace QVR
{
	namespace descriptors
	{
		DescriptorSetLayout::DescriptorSetLayout(VkDevice device, const SetlayoutDescription& desc,
			util::DeletionQueue& deletionQueue)
			: m_device(device), m_description(desc), m_deletionQueue(deletionQueue)
		{
			// Create the descriptor set layout based on the provided description
			std::vector<VkDescriptorSetLayoutBinding> bindings;

			bindings.reserve(desc.bindings.size());

			for (const auto& binding : desc.bindings)
			{
				VkDescriptorSetLayoutBinding layoutBinding{};
				layoutBinding.binding = binding.binding;
				layoutBinding.descriptorType = bindingTypeToVulkan(binding.type);
				layoutBinding.descriptorCount = binding.count;
				layoutBinding.stageFlags = binding.stages;
				layoutBinding.pImmutableSamplers = binding.immutableSamplers.empty() ? nullptr : binding.immutableSamplers.data();
				bindings.push_back(layoutBinding);
			}

			VkDescriptorSetLayoutCreateInfo layoutInfo{};
			layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
			layoutInfo.bindingCount = static_cast<uint32_t>(bindings.size());
			layoutInfo.pBindings = bindings.data();

			if (vkCreateDescriptorSetLayout(m_device, &layoutInfo, nullptr, &m_layout) != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to create descriptor set layout");
			}

			m_deletionQueue.push([this]() { destroy(); });
		}
		void DescriptorSetLayout::destroy()
		{
			if (m_layout != VK_NULL_HANDLE)
			{
				vkDestroyDescriptorSetLayout(m_device, m_layout, nullptr);
				m_layout = VK_NULL_HANDLE;
				std::cout << "Descriptor set layout destroyed!" << std::endl;
			}
			else
			{
				std::cout << "Descriptor set layout already destroyed!" << std::endl;
			}
		}
	}
	
}
