#pragma once
// These two lines are necessary to include Vulkan headers and GLFW headers
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <vector>
// Main header file for the Vulkan application
namespace QVR
{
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
		bool checkValidationLayerSupport();
		void createInstance();
        void initWindow();
        void initVulkan();
        void mainLoop();
        void cleanup();

        const uint32_t WIDTH = 800;
        const uint32_t HEIGHT = 600;

		GLFWwindow* m_pWindow{};
		VkInstance m_VulkanInstance{};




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
