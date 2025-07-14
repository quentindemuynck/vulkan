#include "logicalDeviceManager.h"

#include <set>

namespace QVR
{
	LogicalDeviceManager::LogicalDeviceManager(util::DeletionQueue& queue, PhysicalDeviceManager* physicalDeviceManager, InstanceManager* instanceManager,  bool validation)
		: m_deletionQueue(queue), m_physicalDeviceManager(physicalDeviceManager), m_instanceManager(instanceManager)
	{
		createLogicalDevice(validation);
		m_deletionQueue.push([this]() 
			{
			if (m_logicalDevice != VK_NULL_HANDLE) 
			{
				vkDestroyDevice(m_logicalDevice, nullptr);
				std::cout << "Logical device destroyed!" << std::endl;
			}
			});
	}

	LogicalDeviceManager::~LogicalDeviceManager()
	{
	}

	void LogicalDeviceManager::createLogicalDevice(bool validation)
	{
		PhysicalDeviceManager::QueueFamilyIndices indices = m_physicalDeviceManager->findQueueFamilies(m_physicalDeviceManager->getPhysicalDevice());

		// Creating the queues
		std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;
		std::set<uint32_t> uniqueQueueFamilies = { indices.graphicsFamily.value(), indices.presentFamily.value() };

		float queuePriority = 1.0f;
		for (uint32_t queueFamily : uniqueQueueFamilies) 
		{
			VkDeviceQueueCreateInfo queueCreateInfo{};
			queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
			queueCreateInfo.queueFamilyIndex = queueFamily;
			queueCreateInfo.queueCount = 1;
			queueCreateInfo.pQueuePriorities = &queuePriority;
			queueCreateInfos.push_back(queueCreateInfo);
		}

		// Creating the logical device
		const auto& requiredFeatures = m_physicalDeviceManager->getRequiredFeatures();

		VkDeviceCreateInfo createInfo{};
		createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;

		createInfo.queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size());
		createInfo.pQueueCreateInfos = queueCreateInfos.data();

		createInfo.enabledExtensionCount = 0;

		// Compatibility reasons
		if (validation) {
			createInfo.enabledLayerCount = static_cast<uint32_t>(m_instanceManager->getValidationLayers().size());
			createInfo.ppEnabledLayerNames = m_instanceManager->getValidationLayers().data();
		}
		else {
			createInfo.enabledLayerCount = 0;
		}

		if (vkCreateDevice(m_physicalDeviceManager->getPhysicalDevice(), &createInfo, nullptr, &m_logicalDevice) != VK_SUCCESS) {
			throw std::runtime_error("failed to create logical device!");
		}

		// Queue handles
		vkGetDeviceQueue(m_logicalDevice, indices.graphicsFamily.value(), 0, &m_graphicsQueue);
		vkGetDeviceQueue(m_logicalDevice, indices.presentFamily.value(), 0, &m_presentQueue);

	}
}
