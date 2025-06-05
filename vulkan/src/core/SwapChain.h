#pragma once

#include "../core/Device.h"
#include "../window/Window.h"
#include <vector>
#include <vulkan/vulkan.h>
#include "helpers.h"

namespace QVR {
    const int MAX_FRAMES_IN_FLIGHT = 2;

    class SwapChain {
    public:
        SwapChain(Device& device, Window& window);
        ~SwapChain();


        void setDepthRecreateCallback(std::function<void()> cb) {
            m_depthRecreateCallback = std::move(cb);
        }

        void recreate(VkRenderPass renderPass);
        void cleanup();

        VkSwapchainKHR getSwapChain() const { return m_SwapChain; }
        VkFormat getSwapChainImageFormat() const { return m_SwapChainImageFormat; }
        VkExtent2D getSwapChainExtent() const { return m_SwapChainExtent; }
        const std::vector<VkImageView>& getImageViews() const { return m_SwapChainImageViews; }
        const std::vector<VkFramebuffer>& getFramebuffers() const { return m_SwapChainFramebuffers; }

        void createFramebuffers(VkRenderPass renderPass); // no parameters now
        void setDepthResources(VkImage* depthImage,
            VkDeviceMemory* depthImageMemory,
            VkImageView* depthImageView);


        VkSampler getGBufferSampler() const {
            return m_GBufferSampler;
        }

        VkSampler getHDRSampler()
        {
            return m_HDRSampler;
        }

        // GBuffer
        const std::vector<VkImageView>& getGBufferAlbedoImageViews()   const { return m_GBufferAlbedoImageViews; }
        const std::vector<VkImageView>& getGBufferNormalImageViews()   const { return m_GBufferNormalImageViews; }
        const std::vector<VkImageView>& getGBufferMetallicImageViews() const { return m_GBufferMetallicImageViews; }
        const std::vector<VkImageView>& getGBufferRoughnessImageViews()const { return m_GBufferRoughnessImageViews; }
        const std::vector<VkImageView>& getHDRImageViews()const { return m_HDRImageViews; }



    private:
        void createSwapChain();
        void createImageViews();

        VkSurfaceFormatKHR chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& availableFormats);
        VkPresentModeKHR chooseSwapPresentMode(const std::vector<VkPresentModeKHR>& availablePresentModes);
        VkExtent2D chooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities);

        Device& m_Device;
        Window& m_Window;

        VkSwapchainKHR m_SwapChain{ VK_NULL_HANDLE };
        std::vector<VkImage> m_SwapChainImages;
        std::vector<VkImageView> m_SwapChainImageViews;
        VkFormat m_SwapChainImageFormat;
        VkExtent2D m_SwapChainExtent;
        std::vector<VkFramebuffer> m_SwapChainFramebuffers;

        VkImage* m_pDepthImage = nullptr;
        VkDeviceMemory* m_pDepthImageMemory = nullptr;
        VkImageView* m_pDepthImageView = nullptr;

    	// G-Buffer attachments
        std::vector<VkImage>       m_GBufferAlbedoImages;
        std::vector<VkDeviceMemory> m_GBufferAlbedoMemories;
        std::vector<VkImageView>   m_GBufferAlbedoImageViews;

        std::vector<VkImage>       m_GBufferNormalImages;
        std::vector<VkDeviceMemory> m_GBufferNormalMemories;
        std::vector<VkImageView>   m_GBufferNormalImageViews;

        std::vector<VkImage>       m_GBufferMetallicImages;
        std::vector<VkDeviceMemory> m_GBufferMetallicMemories;
        std::vector<VkImageView>   m_GBufferMetallicImageViews;

        std::vector<VkImage>       m_GBufferRoughnessImages;
        std::vector<VkDeviceMemory> m_GBufferRoughnessMemories;
        std::vector<VkImageView>   m_GBufferRoughnessImageViews;
        VkSampler m_GBufferSampler;

        std::vector<VkImage>       m_HDRImages;
        std::vector<VkDeviceMemory> m_HDRImageMemories;
        std::vector<VkImageView>    m_HDRImageViews;

        VkSampler m_HDRSampler;
        
        void createGBufferResources(); // Helper to create G-Buffer resource
        void createHDRResources();
        std::function<void()>       m_depthRecreateCallback;
    };


}
