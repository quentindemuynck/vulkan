#pragma once
#include "descriptorSetLayout.h"
#include "logicalDeviceManager.h"

namespace QVR
{
	namespace descriptors
	{
		class DescriptorAllocator final
		{
		public:
			DescriptorAllocator(LogicalDeviceManager* device, util::DeletionQueue& deletionQueue, VkDescriptorPoolCreateFlags flags = 0, uint32_t maxSetsPerPool = 512);
			~DescriptorAllocator() = default;
			DescriptorAllocator(const DescriptorAllocator&) = delete;
			DescriptorAllocator& operator=(const DescriptorAllocator&) = delete;
			DescriptorAllocator(DescriptorAllocator&&) = delete;
			DescriptorAllocator& operator=(DescriptorAllocator&&) = delete;

			void resetDescriptorPool();
			VkDescriptorSet allocateDescriptorSet(const descriptors::DescriptorSetLayout& layout);
			std::vector<VkDescriptorSet> allocateDescriptorSets(const std::vector<descriptors::DescriptorSetLayout>& layouts);


		private:
			LogicalDeviceManager* m_deviceManager{ nullptr };
			VkDescriptorPool m_descriptorPool{ VK_NULL_HANDLE };

			util::DeletionQueue& m_deletionQueue;
			uint32_t m_maxSetsPerPool{ 512 }; // Maximum number of sets per pool
			VkDescriptorPoolCreateFlags m_flags{ 0 }; // Flags for the descriptor pool
			void createDescriptorPool();
			void destroyDescriptorPool();

			std::vector<std::pair<VkDescriptorType, uint32_t>> m_capacities =
			{
			{ VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,         256 },
			{ VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,         256 },
			{ VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1024 },
			{ VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,          1024 },
			{ VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,          256 },
			{ VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 128 },
			};
		};

	
	}
	
}
