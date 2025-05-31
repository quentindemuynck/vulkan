#pragma once
#pragma once

// Core Vulkan includes
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>

#include <vector>
#include <array>
#include <unordered_map>
#include <cstdint>
#include <stdexcept>
#include <chrono>
#include <string>

// GLM (for matrices, etc.)
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

// App-specific includes
#include "Camera.h"
#include "helpers.h"
#include "Device.h"
#include "SwapChain.h"
#include "Model.h"

namespace QVR {

    class Renderer {
    public:
        Renderer(Device& device, SwapChain& swapChain, bool& frameBufferResized);
        ~Renderer();

        void drawFrame(const std::vector<Model*>& models, uint32_t currentFrame, Camera& camera);
        VkDescriptorSetLayout getTextureLayout() const {
            return m_DescriptorSetLayout_Textures;
        }

    private:
        VkShaderModule createShaderModule(const std::vector<char>& code);

        // command buffers
        void createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties, VkBuffer& buffer, VkDeviceMemory& bufferMemory);
        void copyBuffer(VkBuffer srcBuffer, VkBuffer dstBuffer, VkDeviceSize size);

        void createCommandBuffers();
        void recordCommandBuffer(VkCommandBuffer commandBuffer, uint32_t imageIndex, const std::vector<Model*>& models);

        void updateUniformBuffer(uint32_t currentImage, Camera& camera);

        void createRenderPass();
        void createDescriptorSetLayout();
        void createGraphicsPipeline();
        void createSyncObjects();
        void createDepthResources();
        void createUniformBuffers();
        void createDescriptorPool();
        void createDescriptorSets();
        void createLightingDescriptors();
        void createLightningPassPipeline();

        Device& m_Device;
        SwapChain& m_SwapChain;

        VkRenderPass m_RenderPass;
        VkDescriptorSetLayout m_DescriptorSetLayout_UBO{ VK_NULL_HANDLE };
        VkDescriptorSetLayout m_DescriptorSetLayout_Textures{ VK_NULL_HANDLE };
       

        VkPipelineLayout m_PipelineLayout{ VK_NULL_HANDLE };
        VkPipeline m_GraphicsPipeline{ VK_NULL_HANDLE };

        std::vector<VkCommandBuffer> m_CommandBuffers;
        std::vector<VkSemaphore> m_ImageAvailableSemaphores;
        std::vector<VkSemaphore> m_RenderFinishedSemaphores;
        std::vector<VkFence> m_InFlightFences;

        std::vector<VkBuffer> m_UniformBuffers;
        std::vector<VkDeviceMemory> m_UniformBuffersMemory;
        std::vector<void*> m_UniformBuffersMapped;

        VkDescriptorPool m_DescriptorPool;
        std::vector<VkDescriptorSet> m_DescriptorSets_UBO;

        // deffered lightning G map
        VkDescriptorSetLayout m_LightingSetLayout{ VK_NULL_HANDLE };
        std::vector<VkDescriptorSet> m_LightingDescriptorSets;
        VkPipeline m_LightingPipeline{ VK_NULL_HANDLE };


        VkImage m_DepthImage;
        VkDeviceMemory m_DepthImageMemory;
        VkImageView m_DepthImageView;

        uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties);
        VkFormat findDepthFormat();
        VkFormat findSupportedFormat(const std::vector<VkFormat>& candidates, VkImageTiling tiling, VkFormatFeatureFlags features);

        uint32_t m_CurrentFrame{ 0 };

		bool& m_FramebufferResized;
    };

} // namespace QVR
