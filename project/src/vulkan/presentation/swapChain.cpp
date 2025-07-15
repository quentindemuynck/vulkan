#include "swapChain.h"

#include <algorithm>
#include <iostream>
#include <ostream>

#include "window.h"

namespace QVR
{
	SwapChain::SwapChain(util::DeletionQueue& deletionQueue, PhysicalDeviceManager* physicalDeviceManager,
		WindowSurface* windowSurface, LogicalDeviceManager* logicalDevice)
		: m_deletionQueue(deletionQueue), m_physicalDeviceManager(physicalDeviceManager),
		m_windowSurface(windowSurface), m_logicalDeviceManager(logicalDevice)
	{
		createSwapChain();
		m_deletionQueue.push([this]()
			{
				destroySwapChain();
				std::cout << "Swap chain destroyed!" << std::endl;
			});
	}

    void SwapChain::createSwapChain()  
    {  
       PhysicalDeviceManager::SwapChainSupportDetails swapChainSupport = m_physicalDeviceManager->querySwapChainSupport(m_physicalDeviceManager->getPhysicalDevice(), m_windowSurface->getSurface());

	   VkSurfaceFormatKHR surfaceFormat = chooseSwapSurfaceFormat(swapChainSupport.formats);
	   VkPresentModeKHR presentMode = chooseSwapPresentMode(swapChainSupport.presentModes);
	   VkExtent2D extent = chooseSwapExtent(swapChainSupport.capabilities, m_window);

	   uint32_t imageCount = swapChainSupport.capabilities.minImageCount + 1;

	   if (swapChainSupport.capabilities.maxImageCount > 0 && imageCount > swapChainSupport.capabilities.maxImageCount) 
	   {
		   imageCount = swapChainSupport.capabilities.maxImageCount;
	   }

		//Creation
	   VkSwapchainCreateInfoKHR createInfo{};
	   createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
	   createInfo.surface = m_windowSurface->getSurface();

	   createInfo.minImageCount = imageCount;
	   createInfo.imageFormat = surfaceFormat.format;
	   createInfo.imageColorSpace = surfaceFormat.colorSpace;
	   createInfo.imageExtent = extent;
	   createInfo.imageArrayLayers = 1;
	   createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT; // directly rendering to the screen

	   PhysicalDeviceManager::QueueFamilyIndices indices = m_physicalDeviceManager->findQueueFamilies(m_physicalDeviceManager->getPhysicalDevice());
	   uint32_t queueFamilyIndices[] = { indices.graphicsFamily.value(), indices.presentFamily.value() };

	   if (indices.graphicsFamily != indices.presentFamily) 
	   {
		   createInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
		   createInfo.queueFamilyIndexCount = 2;
		   createInfo.pQueueFamilyIndices = queueFamilyIndices;
	   }
	   else 
	   {
		   createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
		   createInfo.queueFamilyIndexCount = 0; // Optional
		   createInfo.pQueueFamilyIndices = nullptr; // Optional
	   }

	   createInfo.preTransform = swapChainSupport.capabilities.currentTransform; // No transformation
	   createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; // No alpha blending

	   createInfo.presentMode = presentMode;
	   createInfo.clipped = VK_TRUE; // eg if a window is in front

	   createInfo.oldSwapchain = VK_NULL_HANDLE;

	   if (vkCreateSwapchainKHR(m_logicalDeviceManager->getLogicalDevice(), &createInfo, nullptr, &m_swapChain) != VK_SUCCESS) 
	   {
		   throw std::runtime_error("failed to create swap chain!");
	   }

	   std::cout << "Swap chain created successfully!" << std::endl;
    }

    void SwapChain::destroySwapChain()
    {
		if (m_swapChain != VK_NULL_HANDLE)
		{
			vkDestroySwapchainKHR(m_logicalDeviceManager->getLogicalDevice(), m_swapChain, nullptr);
		}
    }

    VkSurfaceFormatKHR SwapChain::chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& availableFormats)
	{
		for (const auto& availableFormat : availableFormats) 
		{
			if (availableFormat.format == VK_FORMAT_B8G8R8A8_SRGB && availableFormat.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) // standard format
			{
				return availableFormat;
			}
		}

		std::cout << "No suitable swap surface format found, using the first available format." << std::endl;
		return availableFormats[0]; // Fallback to the first available format is fine in most cases
	}

	VkPresentModeKHR SwapChain::chooseSwapPresentMode(const std::vector<VkPresentModeKHR>& availablePresentModes)
	{
		for (const auto& availablePresentMode : availablePresentModes) 
		{
			if (availablePresentMode == VK_PRESENT_MODE_MAILBOX_KHR) // This is the "best mode" but not guaranteed
			{
				return availablePresentMode;
			}
		}

		std::cout << "No mailbox present mode found, using FIFO." << std::endl;
		return VK_PRESENT_MODE_FIFO_KHR; // FIFO is guaranteed to be available, and it is the most reliable mode
	}

	VkExtent2D SwapChain::chooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities, Window* window)
	{
		if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max()) 
		{
			return capabilities.currentExtent;
		}
		else 
		{
			int width, height;
			glfwGetFramebufferSize(window->getWindow(), &width, &height);
			//from the GLFW window size, we need to clamp it to the min and max extents
			VkExtent2D actualExtent = {
				static_cast<uint32_t>(width),
				static_cast<uint32_t>(height)
			};

			actualExtent.width = std::clamp(actualExtent.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
			actualExtent.height = std::clamp(actualExtent.height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height);

			return actualExtent;
		}
	}
}
