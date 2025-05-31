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


    	const std::vector<VkImageView>&getGBufferImageViews() const {
            return m_GBufferImageViews;
        }

        VkSampler getGBufferSampler() const {
            return m_GBufferSampler;
        }

       const  std::vector<VkImage> &getGbufferImagse() const
    	{
            return m_GBufferImages;
    	}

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

    	// G-Buffer attachments (one per swapchain image)
    	std::vector<VkImage>        m_GBufferImages;
        std::vector<VkDeviceMemory>  m_GBufferMemories;
        std::vector<VkImageView>     m_GBufferImageViews;

        VkSampler m_GBufferSampler;
        
        void createGBufferResources(); // Helper to create G-Buffer resource

        std::function<void()>       m_depthRecreateCallback;
    };


}
