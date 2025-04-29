#pragma once

// 1) Tell Vulkan we need Win32‐surface support
#define VK_USE_PLATFORM_WIN32_KHR

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

// 3) Expose the Win32 HWND/HINSTANCE
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>

#include <vector>
#include <optional>
#include "helpers.h"

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEFAULT_ALIGNED_GENTYPES
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>


#include <chrono>

#include "../src/core/Instance.h"
#include "../src/core/Device.h"
#include "../src/window/Window.h"
#include "../src/core/SwapChain.h"
#include "../src/render/TextureArrayManager.h"
#include "../src/render/Material.h"
#include "../src/render/Model.h"
#include "../src/render/Texture.h"
#include "../src/render/Mesh.h"



// Main header file for the Vulkan application
namespace QVR
{
    class VulkanApp
    {
    public:
        void run() 
        {
            initVulkan();
            mainLoop();
            cleanup();
        }

		GLFWwindow* getWindow() const { return m_Window.get(); }
		VulkanApp();

    private:

        // main instance
        void initVulkan();
        void mainLoop();
        void cleanup();


        // Graphic pipeline

		void createGraphicsPipeline();
        VkShaderModule createShaderModule(const std::vector<char>& code);

		// Render pass
		void createRenderPass();

		// Framebuffers

		static void framebufferResizeCallback(GLFWwindow* window, int width, int height)
		{
			auto app = reinterpret_cast<VulkanApp*>(glfwGetWindowUserPointer(window));
			app->m_FramebufferResized = true;
		}

		// command buffers
		void createCommandBuffers();
		void recordCommandBuffer(VkCommandBuffer commandBuffer, uint32_t imageIndex);


        // Draw
		void drawFrame();

		//Sync objs
		void createSyncObjects();

		void createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties, VkBuffer& buffer, VkDeviceMemory& bufferMemory);
		void copyBuffer(VkBuffer srcBuffer, VkBuffer dstBuffer, VkDeviceSize size);
		uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties);


		// Descriptor set
		void createDescriptorSetLayout();

		void createUniformBuffers();
		void createDescriptorPool();
		void createDescriptorSets();

		void updateUniformBuffer(uint32_t currentImage);

		VkFormat findSupportedFormat(const std::vector<VkFormat>& candidates, VkImageTiling tiling, VkFormatFeatureFlags features);

		// Depth buffer
		void createDepthResources();
		VkFormat findDepthFormat();
		bool hasStencilComponent(VkFormat format);


        const uint32_t WIDTH = 800;
        const uint32_t HEIGHT = 600;


		const std::vector<std::string> TEXTURE_PATHS = { "textures/viking_room.png"};
		const std::vector<std::string> MODEL_PATHS = { "models/viking_room.obj" };


		// Window
		const std::vector<const char*> m_RequiredExtensions = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME };

		//Validation layers
		const std::vector<const char*> m_ValidationLayers =
		{
			"VK_LAYER_KHRONOS_validation"
		};

		// Extensions
		const std::vector<const char*> m_DeviceExtensions =
		{
			VK_KHR_SWAPCHAIN_EXTENSION_NAME
		};


		bool m_FramebufferResized = false;

#ifdef NDEBUG
		const bool m_EnableValidationLayers = false;
#else
		const bool m_EnableValidationLayers = true;
#endif

		Window m_Window{ WIDTH, HEIGHT, "Vulkan project - Quentin Demuynck" };
		Instance m_Instance;
		Device m_Device;
		SwapChain m_SwapChain;

		std::vector<std::unique_ptr<QVR::Texture>>  m_Textures;
		std::vector<std::unique_ptr<QVR::Material>> m_Materials;
		std::vector<std::unique_ptr<QVR::Model>>    m_Models;

		VkRenderPass m_RenderPass;
		VkDescriptorSetLayout m_DescriptorSetLayout_UBO;
		VkDescriptorSetLayout m_DescriptorSetLayout_Textures;

		
		VkPipelineLayout m_PipelineLayout;
		VkPipeline m_GraphicsPipeline;

		std::vector<VkCommandBuffer> m_CommandBuffers;

		// Synchronization objects
		std::vector<VkSemaphore> m_ImageAvailableSemaphores;
		std::vector<VkSemaphore> m_RenderFinishedSemaphores;
		std::vector <VkFence> m_InFlightFences;


		std::vector<VkBuffer> m_UniformBuffers;
		std::vector<VkDeviceMemory> m_UniformBuffersMemory;
		std::vector<void*> m_UniformBuffersMapped;

		VkDescriptorPool m_DescriptorPool;
		std::vector<VkDescriptorSet> m_DescriptorSets;

		VkImage m_DepthImage;
		VkDeviceMemory m_DepthImageMemory;
		VkImageView m_DepthImageView;

		uint32_t m_CurrentFrame{ 0 };
    };
}
