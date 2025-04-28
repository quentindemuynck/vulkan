#pragma once

// 1) Tell Vulkan we need Win32‐surface support
#define VK_USE_PLATFORM_WIN32_KHR

// 2) Have GLFW include Vulkan exactly once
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

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>


// Main header file for the Vulkan application
namespace QVR
{
    struct QueueFamilyIndices {
        std::optional<uint32_t> graphicsFamily;
        std::optional<uint32_t> presentFamily;

        bool isComplete() {
            return graphicsFamily.has_value() && presentFamily.has_value();
        }
    };

    struct SwapChainSupportDetails {
        VkSurfaceCapabilitiesKHR capabilities;
        std::vector<VkSurfaceFormatKHR> formats;
        std::vector<VkPresentModeKHR> presentModes;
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

		// Surface
		void createSurface();

        // Swapchain
        bool checkDeviceExtensionSupport(VkPhysicalDevice device);
		SwapChainSupportDetails querySwapChainSupport(VkPhysicalDevice device);
		VkSurfaceFormatKHR chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& availableFormats);
		VkPresentModeKHR chooseSwapPresentMode(const std::vector<VkPresentModeKHR>& availablePresentModes);
		VkExtent2D chooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities);
		void createSwapChain();
		void recreateSwapChain();
		void createImageViews();
		void cleanupSwapChain();
        // Graphic pipeline

		void createGraphicsPipeline();
        VkShaderModule createShaderModule(const std::vector<char>& code);

		// Render pass
		void createRenderPass();

		// Framebuffers
		void createFramebuffers();
		static void framebufferResizeCallback(GLFWwindow* window, int width, int height)
		{
			auto app = reinterpret_cast<TriangleApplication*>(glfwGetWindowUserPointer(window));
			app->m_FramebufferResized = true;
		}

		// command buffers
		void createCommandPool();
		void createCommandBuffers();
		void recordCommandBuffer(VkCommandBuffer commandBuffer, uint32_t imageIndex);
		VkCommandBuffer beginSingleTimeCommands();
		void endSingleTimeCommands(VkCommandBuffer commandBuffer);

        // Draw
		void drawFrame();

		//Sync objs
		void createSyncObjects();

		//Vertex buffer
		void createVertexBuffer();
		void createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties, VkBuffer& buffer, VkDeviceMemory& bufferMemory);
		void copyBuffer(VkBuffer srcBuffer, VkBuffer dstBuffer, VkDeviceSize size);
		uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties);

		// Index buffer
		void createIndexBuffer();

		// Descriptor set
		void createDescriptorSetLayout();

		void createUniformBuffers();
		void createDescriptorPool();
		void createDescriptorSets();

		void updateUniformBuffer(uint32_t currentImage);

		// Image loader
		void createTextureImage();
		void createImage(uint32_t width, uint32_t height, VkFormat format, VkImageTiling tiling, VkImageUsageFlags usage, VkMemoryPropertyFlags properties, VkImage& image, VkDeviceMemory& imageMemory);
		void transitionImageLayout(VkImage image, VkFormat format, VkImageLayout oldLayout, VkImageLayout newLayout);
		void copyBufferToImage(VkBuffer buffer, VkImage image, uint32_t width, uint32_t height);
		VkImageView createImageView(VkImage image, VkFormat format, VkImageAspectFlags aspectFlags);
		void createTextureImageView();
		void createTextureSampler();


		VkFormat findSupportedFormat(const std::vector<VkFormat>& candidates, VkImageTiling tiling, VkFormatFeatureFlags features);

		// Depth buffer
		void createDepthResources();
		VkFormat findDepthFormat();
		bool hasStencilComponent(VkFormat format);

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
        VkSurfaceKHR m_Surface;
		VkQueue m_PresentQueue;
		VkSwapchainKHR m_SwapChain;
		std::vector<VkImage> m_SwapChainImages;
		VkFormat m_SwapChainImageFormat;
		VkExtent2D m_SwapChainExtent;
		std::vector<VkImageView> m_SwapChainImageViews;
		VkRenderPass m_RenderPass;

		VkDescriptorSetLayout m_DescriptorSetLayout;
		VkPipelineLayout m_PipelineLayout;
		VkPipeline m_GraphicsPipeline;

		std::vector<VkFramebuffer> m_SwapChainFramebuffers;

		VkCommandPool m_CommandPool;
		std::vector<VkCommandBuffer> m_CommandBuffers;

		// Synchronization objects
		std::vector<VkSemaphore> m_ImageAvailableSemaphores;
		std::vector<VkSemaphore> m_RenderFinishedSemaphores;
		std::vector <VkFence> m_InFlightFences;

		VkBuffer m_VertexBuffer;
		VkDeviceMemory m_VertexBufferMemory;

		VkBuffer m_IndexBuffer;
		VkDeviceMemory m_IndexBufferMemory;

		std::vector<VkBuffer> m_UniformBuffers;
		std::vector<VkDeviceMemory> m_UniformBuffersMemory;
		std::vector<void*> m_UniformBuffersMapped;

		VkDescriptorPool m_DescriptorPool;
		std::vector<VkDescriptorSet> m_DescriptorSets;

		VkImage m_TextureImage;
		VkDeviceMemory m_TextureImageMemory;
		VkImageView m_TextureImageView;
		VkSampler m_TextureSampler;

		VkImage m_DepthImage;
		VkDeviceMemory m_DepthImageMemory;
		VkImageView m_DepthImageView;

		uint32_t m_CurrentFrame{ 0 };

		
		std::vector<Vertex> m_Vertices =
		{
			 {{-0.5f, -0.5f, 0.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f}},
			{{0.5f, -0.5f, 0.0f}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f}},
			{{0.5f, 0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}},
			{{-0.5f, 0.5f, 0.0f}, {1.0f, 1.0f, 1.0f}, {0.0f, 1.0f}},

			{{-0.5f, -0.5f, -0.5f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f}},
			{{0.5f, -0.5f, -0.5f}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f}},
			{{0.5f, 0.5f, -0.5f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}},
			{{-0.5f, 0.5f, -0.5f}, {1.0f, 1.0f, 1.0f}, {0.0f, 1.0f}}
		};

		std::vector<uint16_t> m_Indices =
		{
			0, 1, 2, 2, 3, 0,
			4, 5, 6, 6, 7, 4
		};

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

		const int MAX_FRAMES_IN_FLIGHT = 2;
		bool m_FramebufferResized = false;

    #ifdef NDEBUG
        const bool m_EnableValidationLayers = false;
    #else
        const bool m_EnableValidationLayers = true;
    #endif
    };
}
