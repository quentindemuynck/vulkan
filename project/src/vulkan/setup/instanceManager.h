#pragma once
#include <iostream>
#include <vulkan/vulkan.h>
#include "structs.h"
#include <GLFW/glfw3.h>

namespace QVR 
{
	class InstanceManager final
	{
	public:
		InstanceManager(util::DeletionQueue& queue);
		InstanceManager(util::DeletionQueue& queue, bool enableValidationLayers);
		~InstanceManager();
		InstanceManager(const InstanceManager&) = delete;
		InstanceManager& operator=(const InstanceManager&) = delete;
		InstanceManager(InstanceManager&&) = delete;
		InstanceManager& operator=(InstanceManager&&) = delete;

		// Getters
		VkInstance getInstance() const { return m_instance; }
		const std::vector<const char*>& getValidationLayers() const { return m_validationLayers; }

		static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
			VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
			VkDebugUtilsMessageTypeFlagsEXT messageType,
			const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
			void* pUserData)
		{

			std::cerr << "validation layer: " << pCallbackData->pMessage << std::endl <<std::endl;

			return VK_FALSE;
		}

	private:
		//consts
		const std::vector<const char*> m_validationLayers =
		{
			"VK_LAYER_KHRONOS_validation"
		};


		// Vulkan
		VkInstance m_instance{ VK_NULL_HANDLE };
		

		util::DeletionQueue& m_deletionQueue;
		bool m_enableValidation { true };

		// helpers
		void init();
		void createInstance();
		bool checkValidationLayerSupport();
		std::vector<VkExtensionProperties> getAvailableExtensions();
		std::vector<const char*> getRequiredExtensions();
	};


}
