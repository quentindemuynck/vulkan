#pragma once
#include <vector>
#include <vulkan/vulkan_core.h>

#include "logicalDeviceManager.h"
#include "physicalDeviceManager.h"
#include "window.h"
#include "windowSurface.h"

namespace QVR
{
	class SwapChain final
	{
	public:

		SwapChain(util::DeletionQueue& deletionQueue ,PhysicalDeviceManager* physicalDeviceManager, WindowSurface* windowSurface, LogicalDeviceManager* logicalDevice);
		~SwapChain() = default;
		SwapChain(const SwapChain&) = delete;
		SwapChain& operator=(const SwapChain&) = delete;
		SwapChain(SwapChain&&) = delete;
		SwapChain& operator=(SwapChain&&) = delete;
		void createSwapChain();
		void destroySwapChain();

		VkSwapchainKHR getSwapChain() const { return m_swapChain; }

	private:
		VkSurfaceFormatKHR chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& availableFormats);
		VkPresentModeKHR chooseSwapPresentMode(const std::vector<VkPresentModeKHR>& availablePresentModes);
		VkExtent2D chooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities, Window* window);

		util::DeletionQueue& m_deletionQueue;

		PhysicalDeviceManager* m_physicalDeviceManager;
		WindowSurface* m_windowSurface;
		Window* m_window;
		LogicalDeviceManager* m_logicalDeviceManager;

		VkSwapchainKHR m_swapChain{ VK_NULL_HANDLE };
	};
}
