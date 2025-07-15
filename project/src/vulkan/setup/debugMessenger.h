#pragma once
#include <iostream>
#include <ostream>
#include <vulkan/vulkan_core.h>
#include "structs.h"

namespace QVR
{
	class DebugMessenger final
	{
	public:
		DebugMessenger(util::DeletionQueue& queue, bool enableValidationLayers, VkInstance instance);
		~DebugMessenger();
		DebugMessenger(const DebugMessenger&) = delete;
		DebugMessenger& operator=(const DebugMessenger&) = delete;
		DebugMessenger(DebugMessenger&&) = delete;
		DebugMessenger& operator=(DebugMessenger&&) = delete;

		static void populateDebugMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT& createInfo);

		static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
			VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
			VkDebugUtilsMessageTypeFlagsEXT messageType,
			const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
			void* pUserData)
		{

			std::cerr << "validation layer: " << pCallbackData->pMessage << std::endl << std::endl;

			return VK_FALSE;
		}

	private:

		VkDebugUtilsMessengerEXT m_debugMessenger { VK_NULL_HANDLE };
		util::DeletionQueue&  m_deletionQueue;

		bool m_enableValidationLayers;

		//Helpers
		void init(VkInstance instance);
		VkResult CreateDebugUtilsMessengerEXT(VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT* pCreateInfo, const VkAllocationCallbacks* pAllocator, VkDebugUtilsMessengerEXT* pDebugMessenger);
	};
}
