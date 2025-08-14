#pragma once
#include <vector>
#include <vulkan/vulkan_core.h>

#include "logicalDeviceManager.h"
#include "physicalDeviceManager.h"
#include "window.h"
#include "windowSurface.h"
#include "functions.h"

namespace QVR
{
	class IPass;

	class SwapChain final
	{
	public:

		SwapChain(util::DeletionQueue& deletionQueue ,PhysicalDeviceManager* physicalDeviceManager, WindowSurface* windowSurface, LogicalDeviceManager* logicalDevice, Window* window);
		~SwapChain() = default;
		SwapChain(const SwapChain&) = delete;
		SwapChain& operator=(const SwapChain&) = delete;
		SwapChain(SwapChain&&) = delete;
		SwapChain& operator=(SwapChain&&) = delete;
		void createSwapChain();
		void destroySwapChain();

		VkSwapchainKHR getSwapChain() const { return m_swapChain; }
		const std::vector<VkImage>& getSwapChainImages() const { return m_swapChainImages; }
		const std::vector<VkImageView>& getSwapChainImageViews() const { return m_swapChainImageViews; }
		VkFormat getSwapChainImageFormat() const { return m_swapChainImageFormat; }
		VkExtent2D getSwapChainExtent() const { return m_swapChainExtent; }
		bool isFrameBuffersResized() const { return m_frameBuffersResized; }

		void recreateSwapChain();
		void setFrameBuffersResized(bool resized) { m_frameBuffersResized = resized; }

		void addPass(IPass* pass) { m_passes.push_back(pass); }
		void cmdTransitionToColorAttachment(VkCommandBuffer cmd, uint32_t index);
		void cmdTransitionToPresent(VkCommandBuffer cmd, uint32_t index);

	private:
		VkSurfaceFormatKHR chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& availableFormats);
		VkPresentModeKHR chooseSwapPresentMode(const std::vector<VkPresentModeKHR>& availablePresentModes);
		VkExtent2D chooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities, Window* window);
		void createSwapChainImageViews();

		util::DeletionQueue& m_deletionQueue;

		PhysicalDeviceManager* m_physicalDeviceManager;
		WindowSurface* m_windowSurface;
		Window* m_window;
		LogicalDeviceManager* m_logicalDeviceManager;

		VkSwapchainKHR m_swapChain{ VK_NULL_HANDLE };
		std::vector<VkImage> m_swapChainImages;
		std::vector<VkImageView> m_swapChainImageViews;
		VkFormat m_swapChainImageFormat;
		VkExtent2D m_swapChainExtent;

		std::vector<IPass*> m_passes; // List of passes that use this swapchain

		bool m_frameBuffersResized{ false };

		std::vector<VkImageLayout> m_swapChainLayouts;

	};
}
