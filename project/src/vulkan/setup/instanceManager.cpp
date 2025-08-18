#include "instanceManager.h"

#include <iostream>
#include <stdexcept>
#include <GLFW/glfw3.h>

#include "debugMessenger.h"
namespace {
	inline void QuietImplicitLayers(bool onlyImplicit = true)
	{
#if defined(_WIN32)
		if (onlyImplicit) { _putenv_s("VK_LOADER_LAYERS_DISABLE", "~implicit~"); }
#else
		if (onlyImplicit) { setenv("VK_LOADER_LAYERS_DISABLE", "~implicit~", 1); }

#endif
	}
}

namespace QVR
{
	InstanceManager::InstanceManager(util::DeletionQueue& queue)
		: m_deletionQueue(queue)
	{
		init();
		//Deletion queue
		m_deletionQueue.push([=]()
			{
				if (m_instance == VK_NULL_HANDLE) return;

				vkDestroyInstance(m_instance, nullptr);
				m_instance = VK_NULL_HANDLE;
				std::cout << "Vulkan instance destroyed!" << std::endl;
			});
	}

	InstanceManager::InstanceManager(util::DeletionQueue& queue, bool enableValidation)
		:m_deletionQueue(queue), m_enableValidation(enableValidation)

	{
		init();
		//Deletion queue
		m_deletionQueue.push([=]()
			{
				if (m_instance == VK_NULL_HANDLE) return;

				vkDestroyInstance(m_instance, nullptr);
				m_instance = VK_NULL_HANDLE;
				std::cout << "Vulkan instance destroyed!" << std::endl;
			});
	}

	InstanceManager::~InstanceManager()
	{
	}

	void InstanceManager::init()
	{

		if (m_enableValidation)
		{
			QuietImplicitLayers(true);
		}
		createInstance();
		getAvailableExtensions();
	}

	void InstanceManager::createInstance() // creates the instance
	{
		VkApplicationInfo appInfo{};
		appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
		appInfo.pApplicationName = "Vulkan renderer";
		appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
		appInfo.pEngineName = "No Engine";
		appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
		appInfo.apiVersion = VK_API_VERSION_1_3;

		VkInstanceCreateInfo createInfo{};
		createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
		createInfo.pApplicationInfo = &appInfo;

		auto extensions = getRequiredExtensions();

		createInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
		createInfo.ppEnabledExtensionNames = extensions.data();

		// Validation layers
		VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo{};
		if (m_enableValidation)
		{
			if (!checkValidationLayerSupport())
			{
				throw std::runtime_error("validation layers requested, but not available!");
			}

			createInfo.enabledLayerCount = static_cast<uint32_t>(m_validationLayers.size());
			createInfo.ppEnabledLayerNames = m_validationLayers.data();

			DebugMessenger::populateDebugMessengerCreateInfo(debugCreateInfo); // debug for the creation of the instance
			createInfo.pNext = (VkDebugUtilsMessengerCreateInfoEXT*)&debugCreateInfo;
		}
		else
		{
			createInfo.enabledLayerCount = 0;
			createInfo.pNext = nullptr;
		}

		// Instance
		if (vkCreateInstance(&createInfo, nullptr, &m_instance) != VK_SUCCESS) 
		{
			throw std::runtime_error("failed to create instance!");
		}
		else
		{
			std::cout << "Vulkan instance created successfully!" << std::endl;
		}
	}

	bool InstanceManager::checkValidationLayerSupport()
	{
		uint32_t layerCount;
		vkEnumerateInstanceLayerProperties(&layerCount, nullptr);

		std::vector<VkLayerProperties> availableLayers(layerCount);
		vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data());

		for (const char* layerName : m_validationLayers) 
		{
			bool layerFound = false;

			for (const auto& layerProperties : availableLayers) 
			{
				if (strcmp(layerName, layerProperties.layerName) == 0) 
				{
					layerFound = true;
					break;
				}
			}

			if (!layerFound) 
			{
				return false;
			}
		}

		return true;
	}

	std::vector<VkExtensionProperties> InstanceManager::getAvailableExtensions()
	{
		// Count available extensions
		uint32_t extensionCount = 0;
		vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, nullptr);

		std::vector<VkExtensionProperties> extensions(extensionCount);
		vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, extensions.data());

		std::cout << "available extensions:\n";

		for (const auto& extension : extensions) {
			std::cout << '\t' << extension.extensionName << '\n';
		}
		return extensions;
	}

	std::vector<const char*> InstanceManager::getRequiredExtensions()
	{
		uint32_t glfwExtensionCount = 0;
		const char** glfwExtensions;
		glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

		std::vector<const char*> extensions(glfwExtensions, glfwExtensions + glfwExtensionCount);

		if (m_enableValidation) 
		{
			extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME); // Extensions
		}

		return extensions;
	}
} 