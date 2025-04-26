#pragma once
// These two lines are necessary to include Vulkan headers and GLFW headers
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <vector>
#include <optional>

// Main header file for the Vulkan application
namespace QVR
{
    struct QueueFamilyIndices 
    {
        std::optional<uint32_t> graphicsFamily;

        bool isComplete() 
        {
            return graphicsFamily.has_value();
        }
    };

    class TriangleApplication 
    {
    public:
        void run() 
        {
			initWindow();
            initVulkan();
            mainLoop();
            cleanup();
        }

		GLFWwindow* getWindow() const { return m_pWindow; }

    private:
		// Validation layers
		bool checkValidationLayerSupport();

        // main instance
		void createInstance();
        void initWindow();
        void initVulkan();
        void mainLoop();
        void cleanup();

		// Debug messenger
		void setupDebugMessenger();
		void populateDebugMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT& createInfo);

		// PhysicalDevice (actual gpu)
		void pickPhysicalDevice();
        bool isDeviceSuitable(VkPhysicalDevice device);

		// Queue families
        QueueFamilyIndices findQueueFamilies(VkPhysicalDevice device);

		// Logical Device
		void createLogicalDevice();
        

		std::vector<const char*> getRequiredExtensions();

        const uint32_t WIDTH = 800;
        const uint32_t HEIGHT = 600;

		GLFWwindow* m_pWindow{};
		VkInstance m_VulkanInstance{};
        VkDebugUtilsMessengerEXT m_DebugMessenger;
        // gets destroyed when the instance is destroyed
        VkPhysicalDevice m_PhysicalDevice{};
        VkDevice m_Device;
        VkQueue m_GraphicsQueue;
		


		//Validation layers
        const std::vector<const char*> m_ValidationLayers =
        {
            "VK_LAYER_KHRONOS_validation"
        };

    #ifdef NDEBUG
        const bool m_EnableValidationLayers = false;
    #else
        const bool m_EnableValidationLayers = true;
    #endif
    };
}
