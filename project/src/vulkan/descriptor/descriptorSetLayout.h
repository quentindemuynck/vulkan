#pragma once  
#include <vector>  
#include <vulkan/vulkan.h>  
#include <span>
#include "descriptorStructs.h"  // Ensure this header is included for Binding and BindingType definitions
#include "structs.h"  // Include any additional structs needed

namespace QVR  
{
	namespace descriptors
	{
		class DescriptorSetLayout final
		{
		public:

			DescriptorSetLayout(VkDevice device, const SetlayoutDescription& desc , util::DeletionQueue& deletionQueue);
			~DescriptorSetLayout() = default;
			DescriptorSetLayout(const DescriptorSetLayout&) = delete;
			DescriptorSetLayout& operator=(const DescriptorSetLayout&) = delete;
			DescriptorSetLayout(DescriptorSetLayout&&) = delete;
			DescriptorSetLayout& operator=(DescriptorSetLayout&&) = delete;

			VkDescriptorSetLayout getLayout() const { return m_layout; }
			const SetlayoutDescription& getDescription() const { return m_description; }

		private:
			void destroy();

			VkDescriptorSetLayout m_layout{ VK_NULL_HANDLE };
			VkDevice m_device{ VK_NULL_HANDLE };
			SetlayoutDescription m_description{};

			util::DeletionQueue& m_deletionQueue;
		};
	}
}