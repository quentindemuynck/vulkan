#include "physicalDeviceManager.h"


#include <iostream>
#include <map>
#include <stdexcept>

namespace QVR
{
	PhysicalDeviceManager::PhysicalDeviceManager(util::DeletionQueue& queue, VkInstance instance)
		: m_deletionQueue(queue)
	{
		pickPhysicalDevice(instance);
	}

	void PhysicalDeviceManager::pickPhysicalDevice(VkInstance instance)
	{
		// Count available physical devices
		uint32_t deviceCount = 0;
		vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);

		std::cout << "Available physical devices: " << deviceCount << "\n";

		if (deviceCount == 0) 
		{
			throw std::runtime_error("failed to find GPUs with Vulkan support!");
		}

		// All devices
		std::vector<VkPhysicalDevice> devices(deviceCount);
		vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data());

		std::multimap<int, VkPhysicalDevice> possibleDevices;

		for (const auto& device : devices) 
		{
			int score = getDeviceRating(device);
			possibleDevices.insert(std::make_pair(score, device));
		}

		if (possibleDevices.rbegin()->first > 0) 
		{
			m_physicalDevice = possibleDevices.rbegin()->second;
		}
		else 
		{
			throw std::runtime_error("failed to find a suitable GPU!");
		}

		if (m_physicalDevice == VK_NULL_HANDLE) 
		{
			throw std::runtime_error("failed to find a suitable GPU!");
		}
	}

	int PhysicalDeviceManager::getDeviceRating(VkPhysicalDevice device)
	{

		VkPhysicalDeviceProperties deviceProperties;
		VkPhysicalDeviceFeatures deviceFeatures;
		vkGetPhysicalDeviceProperties(device, &deviceProperties);
		vkGetPhysicalDeviceFeatures(device, &deviceFeatures);

		int score = 0;

		if (!findQueueFamilies(device).isComplete())
		{
			std::cerr << "No suitable queue family found for device: " << deviceProperties.deviceName << "\n";
			return 0;
		}

		for (auto& req : m_requiredFeatures) 
		{
			if (!(deviceFeatures.*(req.member))) 
			{
				std::cerr << "Required device feature not supported: " << req.name << "\n";
				return 0;
			}
		}

		// Discrete GPUs have a significant performance advantage
		if (deviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
			score += 10000;
		}


		score += int(100.0f / deviceProperties.limits.timestampPeriod); // +1 per 100ns timestamp period, lower is better
		score += deviceProperties.limits.maxPushConstantsSize / 128; // +1 per 128 bytes



		// Maximum possible size of textures affects graphics quality
		score += deviceProperties.limits.maxImageDimension2D;

		std::cout << "Device: " << deviceProperties.deviceName << " has a score of: " << score << "\n";
		return score;
	}

	PhysicalDeviceManager::QueueFamilyIndices PhysicalDeviceManager::findQueueFamilies(VkPhysicalDevice device)
	{
		QueueFamilyIndices indices{};

		std::optional<uint32_t> graphicsFamily; // Any value could be a queue family so we use optional to check if we found one

		uint32_t queueFamilyCount = 0;
		vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, nullptr);

		std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
		vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, queueFamilies.data());

		// Find atleast one  family that supportes the graphics bit
		int i = 0;
		for (const auto& queueFamily : queueFamilies) 
		{
			if (queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT) 
			{
				indices.graphicsFamily = i;
			}

			if (indices.isComplete())
			{
				break;
			}

			i++;
		}

		return indices;
	}
}

