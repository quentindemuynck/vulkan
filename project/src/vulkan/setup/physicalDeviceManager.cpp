#include "physicalDeviceManager.h"


#include <iostream>
#include <map>
#include <stdexcept>
#include <set>

#include "swapChain.h"

namespace QVR
{
	PhysicalDeviceManager::PhysicalDeviceManager(util::DeletionQueue& queue, VkInstance instance, VkSurfaceKHR surface)
		: m_deletionQueue(queue), m_surface(surface)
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

		VkPhysicalDeviceProperties deviceProperties;
		vkGetPhysicalDeviceProperties(m_physicalDevice, &deviceProperties);

		m_vulkanLimits.minSSBOOffsetAlign = deviceProperties.limits.minStorageBufferOffsetAlignment;
		m_vulkanLimits.minUBOOffsetAlign = deviceProperties.limits.minUniformBufferOffsetAlignment;
		m_vulkanLimits.maxAnisotropy = deviceProperties.limits.maxSamplerAnisotropy;

		std::cout << "Selected physical device: " <<  deviceProperties.deviceName << "\n";
	}

	int PhysicalDeviceManager::getDeviceRating(VkPhysicalDevice device)
	{

		VkPhysicalDeviceProperties deviceProperties;
		VkPhysicalDeviceFeatures deviceFeatures;
		VkPhysicalDeviceVulkan13Features deviceVulkan13Features{ VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES };

		VkPhysicalDeviceFeatures2 features2{};
		features2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
		features2.pNext = &deviceVulkan13Features;

		vkGetPhysicalDeviceProperties(device, &deviceProperties);
		vkGetPhysicalDeviceFeatures(device, &deviceFeatures);
		vkGetPhysicalDeviceFeatures2(device, &features2);

		int score = 0;

		//Queue families
		if (!findQueueFamilies(device).isComplete())
		{
			std::cerr << "No suitable queue family found for device: " << deviceProperties.deviceName << "\n";
			return 0;
		}

		// features
		for (auto& req : m_requiredFeatures) 
		{
			if (!(deviceFeatures.*(req.member))) 
			{
				std::cerr << "Required device feature not supported: " << req.name << "\n";
				return 0;
			}
		}

		for (auto& req : m_requiredFeatures13) {
			if ((deviceVulkan13Features.*(req.member)) != VK_TRUE) {
				std::cerr << "Required Vulkan 1.3 feature not supported: " << req.name << "\n";
				return 0;
			}
		}

		// Extensions
		if (!checkDeviceExtensionSupport(device))
		{
			std::cerr << "Required device extension not supported for device: " << deviceProperties.deviceName << "\n";
			return 0;
		}

		// Swap chain support
		auto swapChainSupport = querySwapChainSupport(device, m_surface);
		if (swapChainSupport.formats.empty() || swapChainSupport.presentModes.empty())
		{
			std::cerr << "Swap chain not supported for device: " << deviceProperties.deviceName << "\n";
			return 0;
		}



		// Discrete GPUs have a significant performance advantage
		if (deviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) 
		{
			score += 10000;
		}


		score += int(100.0f / deviceProperties.limits.timestampPeriod); // +1 per 100ns timestamp period, lower is better
		score += deviceProperties.limits.maxPushConstantsSize / 128; // +1 per 128 bytes



		// Maximum possible size of textures affects graphics quality
		score += deviceProperties.limits.maxImageDimension2D;

		std::cout << "Device: " << deviceProperties.deviceName << " has a score of: " << score << "\n";
		return score;
	}

	bool PhysicalDeviceManager::checkDeviceExtensionSupport(VkPhysicalDevice device)
	{
		// Enumerate extensions
		uint32_t extensionCount;
		vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, nullptr);

		std::vector<VkExtensionProperties> availableExtensions(extensionCount);
		vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, availableExtensions.data());

		// erasing all required extensions if all are gone means they are available
		std::set<std::string> requiredExtensions(m_requiredExtensions.begin(), m_requiredExtensions.end());

		for (const auto& extension : availableExtensions) 
		{
			requiredExtensions.erase(extension.extensionName);
		}

		return requiredExtensions.empty();

	}

	PhysicalDeviceManager::QueueFamilyIndices PhysicalDeviceManager::findQueueFamilies(VkPhysicalDevice device)
	{
		QueueFamilyIndices indices{};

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

			VkBool32 presentSupport = false;
			vkGetPhysicalDeviceSurfaceSupportKHR(device, i, m_surface, &presentSupport);

			if (presentSupport)
			{
				indices.presentFamily = i;
			}

			if (indices.isComplete())
			{
				break;
			}

			i++;
		}

		return indices;
	}

	PhysicalDeviceManager::SwapChainSupportDetails PhysicalDeviceManager::querySwapChainSupport(VkPhysicalDevice device, VkSurfaceKHR surface)
	{
		SwapChainSupportDetails details;

		// Get surface capabilities
		vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, surface, &details.capabilities);

		// Get formats
		uint32_t formatCount;
		vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, nullptr);

		if (formatCount != 0)
		{
			details.formats.resize(formatCount);
			vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, details.formats.data());
		}

		// Get present modes
		uint32_t presentModeCount;
		vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentModeCount, nullptr);

		if (presentModeCount != 0) {
			details.presentModes.resize(presentModeCount);
			vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentModeCount, details.presentModes.data());
		}

		return details;
	}
}

