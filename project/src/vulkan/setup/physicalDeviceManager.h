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

		struct QueueFamilyIndices
		{
			std::optional<uint32_t> graphicsFamily;
			std::optional<uint32_t> presentFamily;


			bool isComplete() const
			{
				return graphicsFamily.has_value() && presentFamily.has_value();
			}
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
		const std::array<RequiredFeature, 1> getRequiredFeatures() const { return m_requiredFeatures; }


	private:
		void pickPhysicalDevice(VkInstance instance , VkSurfaceKHR surface);
		int getDeviceRating(VkPhysicalDevice device);

		util::DeletionQueue& m_deletionQueue;

		VkPhysicalDevice m_physicalDevice{ VK_NULL_HANDLE };
		const std::array<RequiredFeature, 1> m_requiredFeatures{ {
	{ &VkPhysicalDeviceFeatures::geometryShader, "geometryShader" }
		} };

	};
}
