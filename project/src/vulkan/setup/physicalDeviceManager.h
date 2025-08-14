#pragma once
#include <vulkan/vulkan.h>
#include "structs.h"
#include <optional>
#include <array>

namespace QVR
{
	class PhysicalDeviceManager final
	{
	public:

		struct RequiredFeature
		{
			VkBool32  VkPhysicalDeviceFeatures::* member;
			const char* name;
		};

		struct RequiredFeature13
		{
			VkBool32  VkPhysicalDeviceVulkan13Features::* member;
			const char* name;
		};

		struct QueueFamilyIndices
		{
			std::optional<uint32_t> graphicsFamily;
			std::optional<uint32_t> presentFamily;


			bool isComplete() const
			{
				return graphicsFamily.has_value() && presentFamily.has_value();
			}
		};

		struct SwapChainSupportDetails
		{
			VkSurfaceCapabilitiesKHR capabilities;
			std::vector<VkSurfaceFormatKHR> formats;
			std::vector<VkPresentModeKHR> presentModes;
		};

		PhysicalDeviceManager(util::DeletionQueue& queue, VkInstance instance, VkSurfaceKHR surface);
		~PhysicalDeviceManager() = default;
		PhysicalDeviceManager(const PhysicalDeviceManager&) = delete;
		PhysicalDeviceManager& operator=(const PhysicalDeviceManager&) = delete;
		PhysicalDeviceManager(PhysicalDeviceManager&&) = delete;
		PhysicalDeviceManager& operator=(PhysicalDeviceManager&&) = delete;

		// Getters
		VkPhysicalDevice getPhysicalDevice() const { return m_physicalDevice; }
		QueueFamilyIndices findQueueFamilies(VkPhysicalDevice device);
		const std::array<RequiredFeature, 2> getRequiredFeatures() const { return m_requiredFeatures; }

		const std::array<RequiredFeature13, 1>& getRequiredFeatures13() const { return m_requiredFeatures13; }
		const std::vector<const char*>& getRequiredExtensions() const { return m_requiredExtensions; }
		SwapChainSupportDetails querySwapChainSupport(VkPhysicalDevice device, VkSurfaceKHR surface);
		util::VulkanLimits& getVulkanLimits() { return m_vulkanLimits; }


	private:
		void pickPhysicalDevice(VkInstance instance);
		int getDeviceRating(VkPhysicalDevice device);
		bool checkDeviceExtensionSupport(VkPhysicalDevice device);


		util::DeletionQueue& m_deletionQueue;

		VkPhysicalDevice m_physicalDevice{ VK_NULL_HANDLE };
		const std::array<RequiredFeature, 2> m_requiredFeatures{ {
	{ &VkPhysicalDeviceFeatures::geometryShader,    "geometryShader" },
	{ &VkPhysicalDeviceFeatures::samplerAnisotropy, "anisotropy"     },
} };

		const std::array<RequiredFeature13, 1> m_requiredFeatures13{ {
			{ &VkPhysicalDeviceVulkan13Features::dynamicRendering, "dynamicRendering" }
		} };


		const std::vector<const char*> m_requiredExtensions = {
			VK_KHR_SWAPCHAIN_EXTENSION_NAME
		};

		VkSurfaceKHR m_surface{ VK_NULL_HANDLE };

		util::VulkanLimits m_vulkanLimits{};

	};
}
