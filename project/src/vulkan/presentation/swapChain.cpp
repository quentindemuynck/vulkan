#include "swapChain.h"

#include <algorithm>
#include <iostream>
#include <ostream>

#include "Ipass.h"
#include "window.h"

namespace QVR
{
	SwapChain::SwapChain(util::DeletionQueue& deletionQueue, PhysicalDeviceManager* physicalDeviceManager,
		WindowSurface* windowSurface, LogicalDeviceManager* logicalDevice, Window* window)
		: m_deletionQueue(deletionQueue), m_physicalDeviceManager(physicalDeviceManager),
		m_windowSurface(windowSurface), m_logicalDeviceManager(logicalDevice), m_window(window)
	{
		createSwapChain();
		createSwapChainImageViews();
		m_deletionQueue.push([this]()
			{
				destroySwapChain();
				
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
	   // Get the images from the swap chain
	   uint32_t swapChainImageCount;
	   vkGetSwapchainImagesKHR(m_logicalDeviceManager->getLogicalDevice(), m_swapChain, &swapChainImageCount, nullptr);
	   m_swapChainImages.resize(swapChainImageCount);
	   vkGetSwapchainImagesKHR(m_logicalDeviceManager->getLogicalDevice(), m_swapChain, &swapChainImageCount, m_swapChainImages.data());

		// Stroing the variables
	   m_swapChainImageFormat = surfaceFormat.format;
	   m_swapChainExtent = extent;

	   std::cout << "Swap chain created successfully!" << std::endl;
    }

    void SwapChain::destroySwapChain()
    {
		for (auto imageView : m_swapChainImageViews) 
		{
			vkDestroyImageView(m_logicalDeviceManager->getLogicalDevice(), imageView, nullptr);
			std::cout << "Swap chain image view destroyed!" << std::endl;
			imageView = VK_NULL_HANDLE; 
		}

		if (m_swapChain != VK_NULL_HANDLE)
		{
			vkDestroySwapchainKHR(m_logicalDeviceManager->getLogicalDevice(), m_swapChain, nullptr);
			m_swapChain = VK_NULL_HANDLE;
			std::cout << "Swap chain destroyed!" << std::endl;
		}

		bool printed = false;
		for (auto framebuffer : m_frameBuffers)
		{
			if (framebuffer != VK_NULL_HANDLE)
			{
				vkDestroyFramebuffer(m_logicalDeviceManager->getLogicalDevice(), framebuffer, nullptr);
				if (!printed) // Only print once)
					std::cout << "Swap chain framebuffers destroyed!" << std::endl;
				framebuffer = VK_NULL_HANDLE; // Set to null after destruction
				printed = true;
			}
		}
    }

	void SwapChain::createFrameBuffers(IPass& pass)
	{
		const VkRenderPass renderPass = pass.getRenderPass()->get();
		const size_t n = m_swapChainImageViews.size();
		m_frameBuffers.resize(n);

		for (size_t i = 0; i < n; ++i)
		{
			std::array<VkImageView, 2> attachments = {
				m_swapChainImageViews[i],          
				pass.getDepthImage()->getImageView()          
			};

			VkFramebufferCreateInfo framebufferInfo{};
			framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
			framebufferInfo.renderPass = renderPass;                          
			framebufferInfo.attachmentCount = static_cast<uint32_t>(attachments.size());
			framebufferInfo.pAttachments = attachments.data();
			framebufferInfo.width = m_swapChainExtent.width;
			framebufferInfo.height = m_swapChainExtent.height;
			framebufferInfo.layers = 1;

			if (vkCreateFramebuffer(m_logicalDeviceManager->getLogicalDevice(),
				&framebufferInfo, nullptr, &m_frameBuffers[i]) != VK_SUCCESS)
			{
				throw std::runtime_error("failed to create framebuffer!");
			}
		}

		std::cout << "Swap chain framebuffers created successfully!" << std::endl;
		m_pass = &pass;
	}


    void SwapChain::recreateSwapChain()
    {

		int width = 0, height = 0;
		glfwGetFramebufferSize(m_window->getWindow(), &width, &height);
		while (width == 0 || height == 0) {
			glfwGetFramebufferSize(m_window->getWindow(), &width, &height);
			glfwWaitEvents();
		}

		if (!m_pass)
		{
			return;
		}

		vkDeviceWaitIdle(m_logicalDeviceManager->getLogicalDevice());

		destroySwapChain();
		createSwapChain();
		createSwapChainImageViews();
		m_pass->swapChainRecreation();
		createFrameBuffers(*m_pass);

		std::cout << "Swap chain recreated successfully!" << std::endl;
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

	void SwapChain::createSwapChainImageViews()
	{
		m_swapChainImageViews.resize(m_swapChainImages.size());
		for (size_t i = 0; i < m_swapChainImages.size(); i++)
		{
			VkImageViewCreateInfo createInfo{};
			createInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
			createInfo.image = m_swapChainImages[i];
			createInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
			createInfo.format = m_swapChainImageFormat;
			createInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY; //  default mapping
			createInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY; //  default mapping
			createInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY; //  default mapping
			createInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY; //  default mapping
			createInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
			createInfo.subresourceRange.baseMipLevel = 0;
			createInfo.subresourceRange.levelCount = 1;
			createInfo.subresourceRange.baseArrayLayer = 0;
			createInfo.subresourceRange.layerCount = 1;
			if (vkCreateImageView(m_logicalDeviceManager->getLogicalDevice(), &createInfo, nullptr, &m_swapChainImageViews[i]) != VK_SUCCESS)
			{
				throw std::runtime_error("failed to create image views!");
			}
		}
		std::cout << "Swap chain image views created successfully!" << std::endl;
	}
}
