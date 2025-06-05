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

struct Light;

namespace QVR {

    class Renderer {
    public:
        Renderer(Device& device, SwapChain& swapChain, bool& frameBufferResized);
        ~Renderer();

        void drawFrame(const std::vector<Model*>& models, uint32_t currentFrame, Camera& camera);
        VkDescriptorSetLayout getTextureLayout() const {
            return m_DescriptorSetLayout_Textures;
        }
        void addLight(Light light);

    private:
        VkShaderModule createShaderModule(const std::vector<char>& code);
        //pipeline creator helper
        VkPipeline createGeneralPipeline(
            const std::string& vertPath,
            const std::string& fragPath,
            VkPipelineLayout       pipelineLayout,
            VkRenderPass           renderPass,
            uint32_t               subpassIndex,
            bool                   bakeStaticViewport,
            bool                   enableDepthTest,
            bool                   enableDepthWrite,
            const std::vector<VkPipelineColorBlendAttachmentState>& blendAttachments,
            const std::vector<VkVertexInputBindingDescription>& bindingDescs,
            const std::vector<VkVertexInputAttributeDescription>& attributeDescs,
            bool cull = true
        );

        void createPipelines();
            
        // command buffers
        void createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties, VkBuffer& buffer, VkDeviceMemory& bufferMemory);
        void copyBuffer(VkBuffer srcBuffer, VkBuffer dstBuffer, VkDeviceSize size);

        void createCommandBuffers();
        void recordCommandBuffer(VkCommandBuffer commandBuffer, uint32_t imageIndex, const std::vector<Model*>& models);

        void updateUniformBuffer(uint32_t currentImage, Camera& camera);

        void createRenderPass();
        void createDescriptorSetLayout();
        void createSyncObjects();
        void createDepthResources();
        void createUniformBuffers();
        void createDescriptorPool();
        void createDescriptorSets();
        void createLightingDescriptors();

        void updateLights(uint32_t currentImage);


        Device& m_Device;
        SwapChain& m_SwapChain;

        VkRenderPass m_RenderPass;
        VkDescriptorSetLayout m_DescriptorSetLayout_UBO{ VK_NULL_HANDLE };
        VkDescriptorSetLayout m_DescriptorSetLayout_Textures{ VK_NULL_HANDLE };
       

        VkPipelineLayout m_PipelineLayout{ VK_NULL_HANDLE };

        std::vector<VkCommandBuffer> m_CommandBuffers;
        std::vector<VkSemaphore> m_ImageAvailableSemaphores;
        std::vector<VkSemaphore> m_RenderFinishedSemaphores;
        std::vector<VkFence> m_InFlightFences;

        std::vector<VkBuffer> m_UniformBuffers;
        std::vector<VkDeviceMemory> m_UniformBuffersMemory;
        std::vector<void*> m_UniformBuffersMapped;

        // Inverse?matrix uniform buffers (one per frame-in-flight)
        std::vector<VkBuffer>       m_InverseUniformBuffers;
        std::vector<VkDeviceMemory> m_InverseUniformBuffersMemory;
        std::vector<void*>          m_InverseUniformBuffersMapped;

        VkDescriptorPool m_DescriptorPool;
        std::vector<VkDescriptorSet> m_DescriptorSets_UBO;

        // deffered lightning G map
        VkDescriptorSetLayout m_LightingSetLayout{ VK_NULL_HANDLE };
        std::vector<VkDescriptorSet> m_LightingDescriptorSets;

        //Pipelines
        VkPipeline m_LightingPipeline{ VK_NULL_HANDLE };
        VkPipeline m_GbufferPipeline{ VK_NULL_HANDLE };
        VkPipeline m_DepthPrepassPipeline{ VK_NULL_HANDLE };
        VkPipeline m_BlittingPipeline{ VK_NULL_HANDLE };


        std::vector<VkBuffer>       m_LightCountUBOs;
        std::vector<VkDeviceMemory> m_LightCountUBOMem;
        std::vector<void*>          m_LightCountUBOMap;

        // One SSBO for storing all lights
        VkBuffer       m_LightSSBO = VK_NULL_HANDLE;
        VkDeviceMemory m_LightSSBOMemory = VK_NULL_HANDLE;


        VkImage m_DepthImage;
        VkDeviceMemory m_DepthImageMemory;
        VkImageView m_DepthImageView;

        uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties);
        VkFormat findDepthFormat();
        VkFormat findSupportedFormat(const std::vector<VkFormat>& candidates, VkImageTiling tiling, VkFormatFeatureFlags features);

        std::vector<Light> m_SceneLights;

        uint32_t m_CurrentFrame{ 0 };

		bool& m_FramebufferResized;
    };

} // namespace QVR
