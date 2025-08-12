#include "descriptorAllocator.h"

namespace QVR
{
	namespace descriptors
	{
		DescriptorAllocator::DescriptorAllocator(LogicalDeviceManager* device,  util::DeletionQueue& deletionQueue, VkDescriptorPoolCreateFlags flags,
			uint32_t maxSetsPerPool )
			:m_deviceManager(device), m_flags(flags), m_maxSetsPerPool(maxSetsPerPool), m_deletionQueue(deletionQueue)
		{
		}

		void DescriptorAllocator::resetDescriptorPool()
		{
			if (m_descriptorPool != VK_NULL_HANDLE)
			{
				vkResetDescriptorPool(m_deviceManager->getLogicalDevice(), m_descriptorPool, 0);
			}
			else
			{
				createDescriptorPool();
			}
		}

		VkDescriptorSet DescriptorAllocator::allocateDescriptorSet(const descriptors::DescriptorSetLayout& layout)
		{
			if (m_descriptorPool == VK_NULL_HANDLE)
			{
				createDescriptorPool();
			}
			VkDescriptorSetLayout setLayout = layout.getLayout();

			VkDescriptorSetAllocateInfo allocInfo{};
			allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
			allocInfo.descriptorPool = m_descriptorPool;
			allocInfo.descriptorSetCount = 1;
			allocInfo.pSetLayouts = &setLayout;
			VkDescriptorSet descriptorSet;
			if (vkAllocateDescriptorSets(m_deviceManager->getLogicalDevice(), &allocInfo, &descriptorSet) != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to allocate descriptor set");
			}
			return descriptorSet;
		}

		std::vector<VkDescriptorSet> DescriptorAllocator::allocateDescriptorSets(
			const std::vector<descriptors::DescriptorSetLayout>& layouts)
		{
			if (m_descriptorPool == VK_NULL_HANDLE)
			{
				createDescriptorPool();
			}
			std::vector<VkDescriptorSetLayout> setLayouts;

			setLayouts.reserve(layouts.size());
			for (const auto& layout : layouts)
			{
				setLayouts.push_back(layout.getLayout());
			}

			VkDescriptorSetAllocateInfo allocInfo{};
			allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
			allocInfo.descriptorPool = m_descriptorPool;
			allocInfo.descriptorSetCount = static_cast<uint32_t>(setLayouts.size());
			allocInfo.pSetLayouts = setLayouts.data();
			std::vector<VkDescriptorSet> descriptorSets;
			if (vkAllocateDescriptorSets(m_deviceManager->getLogicalDevice(), &allocInfo, descriptorSets.data()) != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to allocate descriptor set");
			}
			return descriptorSets;
		}

		void DescriptorAllocator::createDescriptorPool()
		{
			std::vector<VkDescriptorPoolSize> poolSizes;
			for (const auto& capacity : m_capacities)
			{
				poolSizes.push_back({ capacity.first, capacity.second});
			}

			VkDescriptorPoolCreateInfo poolInfo{};
			poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
			poolInfo.flags = m_flags;
			poolInfo.maxSets = m_maxSetsPerPool;
			poolInfo.poolSizeCount = static_cast<uint32_t>(poolSizes.size());
			poolInfo.pPoolSizes = poolSizes.data();
			if (vkCreateDescriptorPool(m_deviceManager->getLogicalDevice(), &poolInfo, nullptr, &m_descriptorPool) != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to create descriptor pool");
			}

			m_deletionQueue.push([this]() { destroyDescriptorPool(); });

			std::cout << "Descriptor pool created with " << m_maxSetsPerPool << " sets per pool." << std::endl;
		}

		void DescriptorAllocator::destroyDescriptorPool()
		{
			if (m_descriptorPool != VK_NULL_HANDLE)
			{
				vkDestroyDescriptorPool(m_deviceManager->getLogicalDevice(), m_descriptorPool, nullptr);
				m_descriptorPool = VK_NULL_HANDLE;
				std::cout << "Descriptor pool destroyed!" << std::endl;
			}
			else
			{
				std::cout << "Descriptor pool already destroyed!" << std::endl;
			}
		}
	}
}