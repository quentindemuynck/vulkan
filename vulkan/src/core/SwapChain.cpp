// SwapChain.cpp
#include "SwapChain.h"
#include "helpers.h" // For createImageView and helper methods
#include <stdexcept>
#include <algorithm>
#include <limits>
#include <array>

namespace QVR {

    SwapChain::SwapChain(Device& device, Window& window)
        : m_Device(device), m_Window(window)
    {
        createSwapChain();
        createGBufferResources();
        createImageViews();

    }


    SwapChain::~SwapChain()
    {
        cleanup();
    }

    void SwapChain::cleanup()
    {



        vkDestroySampler(m_Device.logical(),
            m_GBufferSampler,
            nullptr);

        for (auto framebuffer : m_SwapChainFramebuffers) {
            vkDestroyFramebuffer(m_Device.logical(), framebuffer, nullptr);
        }
        m_SwapChainFramebuffers.clear();

        for (auto imageView : m_SwapChainImageViews) {
            vkDestroyImageView(m_Device.logical(), imageView, nullptr);
        }
        m_SwapChainImageViews.clear();
    	
        for (auto view : m_GBufferImageViews) {
            vkDestroyImageView(m_Device.logical(), view, nullptr);
        }
        for (size_t i = 0; i < m_GBufferImages.size(); ++i) {
            vkDestroyImage(m_Device.logical(), m_GBufferImages[i], nullptr);
            vkFreeMemory(m_Device.logical(), m_GBufferMemories[i], nullptr);
        }
        m_GBufferImageViews.clear();
        m_GBufferImages.clear();
        m_GBufferMemories.clear();

        if (m_SwapChain != VK_NULL_HANDLE) {
            vkDestroySwapchainKHR(m_Device.logical(), m_SwapChain, nullptr);
            m_SwapChain = VK_NULL_HANDLE;
        }


    }


    void SwapChain::setDepthResources(VkImage* depthImage,
            VkDeviceMemory* depthImageMemory,
            VkImageView* depthImageView)
    {
            m_pDepthImage = depthImage;
            m_pDepthImageMemory = depthImageMemory;
            m_pDepthImageView = depthImageView;
    }

        void SwapChain::recreate(VkRenderPass renderPass)
        {
            int width = 0, height = 0;
            glfwGetFramebufferSize(m_Window.get(), &width, &height);
            while (width == 0 || height == 0) {
                glfwGetFramebufferSize(m_Window.get(), &width, &height);
                glfwWaitEvents();
            }

            vkDeviceWaitIdle(m_Device.logical());

            // 1) destroy old color framebuffers & image?views
            cleanup();

            // 2) destroy old depth resources
            if (m_pDepthImageView && *m_pDepthImageView != VK_NULL_HANDLE) {
                vkDestroyImageView(m_Device.logical(), *m_pDepthImageView, nullptr);
                *m_pDepthImageView = VK_NULL_HANDLE;
            }
            if (m_pDepthImage && *m_pDepthImage != VK_NULL_HANDLE) {
                vkDestroyImage(m_Device.logical(), *m_pDepthImage, nullptr);
                *m_pDepthImage = VK_NULL_HANDLE;
            }
            if (m_pDepthImageMemory && *m_pDepthImageMemory != VK_NULL_HANDLE) {
                vkFreeMemory(m_Device.logical(), *m_pDepthImageMemory, nullptr);
                *m_pDepthImageMemory = VK_NULL_HANDLE;
            }

            // 3) recreate the swap?chain & its views
            createSwapChain();
            createGBufferResources();
            createImageViews();

            if (m_depthRecreateCallback) {
                m_depthRecreateCallback();
            }
            // 4) now the caller (your VulkanApp) should re?create
           

            createFramebuffers(renderPass);
        }


    void SwapChain::createSwapChain()
    {
        SwapChainSupportDetails swapChainSupport = m_Device.querySwapChainSupport(m_Device.physical());

        VkSurfaceFormatKHR surfaceFormat = chooseSwapSurfaceFormat(swapChainSupport.formats);
        VkPresentModeKHR presentMode = chooseSwapPresentMode(swapChainSupport.presentModes);
        VkExtent2D extent = chooseSwapExtent(swapChainSupport.capabilities);

        uint32_t imageCount = swapChainSupport.capabilities.minImageCount;
        if (swapChainSupport.capabilities.maxImageCount > 0 && imageCount > swapChainSupport.capabilities.maxImageCount) {
            imageCount = swapChainSupport.capabilities.maxImageCount;
        }

        VkSwapchainCreateInfoKHR createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
        createInfo.surface = m_Device.surface();

        createInfo.minImageCount = imageCount;
        createInfo.imageFormat = surfaceFormat.format;
        createInfo.imageColorSpace = surfaceFormat.colorSpace;
        createInfo.imageExtent = extent;
        createInfo.imageArrayLayers = 1;
        createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

        QueueFamilyIndices indices = m_Device.findQueueFamilies(m_Device.physical());
        uint32_t queueFamilyIndices[] = { indices.graphicsFamily.value(), indices.presentFamily.value() };

        if (indices.graphicsFamily != indices.presentFamily) {
            createInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
            createInfo.queueFamilyIndexCount = 2;
            createInfo.pQueueFamilyIndices = queueFamilyIndices;
        }
        else {
            createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
        }

        createInfo.preTransform = swapChainSupport.capabilities.currentTransform;
        createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
        createInfo.presentMode = presentMode;
        createInfo.clipped = VK_TRUE;

        if (vkCreateSwapchainKHR(m_Device.logical(), &createInfo, nullptr, &m_SwapChain) != VK_SUCCESS) {
            throw std::runtime_error("failed to create swap chain!");
        }

        vkGetSwapchainImagesKHR(m_Device.logical(), m_SwapChain, &imageCount, nullptr);
        m_SwapChainImages.resize(imageCount);
        vkGetSwapchainImagesKHR(m_Device.logical(), m_SwapChain, &imageCount, m_SwapChainImages.data());

        m_SwapChainImageFormat = surfaceFormat.format;
        m_SwapChainExtent = extent;
    }

    void SwapChain::createImageViews()
    {
        m_SwapChainImageViews.resize(m_SwapChainImages.size());

        for (size_t i = 0; i < m_SwapChainImages.size(); i++) {
            m_SwapChainImageViews[i] = m_Device.createImageView(m_SwapChainImages[i], m_SwapChainImageFormat, VK_IMAGE_ASPECT_COLOR_BIT);
        }

    }

    void SwapChain::createFramebuffers(VkRenderPass renderPass) {
        m_SwapChainFramebuffers.resize(m_SwapChainImageViews.size());

        for (size_t i = 0; i < m_SwapChainImageViews.size(); i++) {
            assert(i < m_GBufferImages.size());

            std::array<VkImageView, 3> attachments = {
                m_SwapChainImageViews[i], // swapchain color (index 0)
                m_GBufferImageViews[i],   // G-Buffer (index 1)
                *m_pDepthImageView          // depth (index 2)
            };

            VkFramebufferCreateInfo fbInfo{};
            fbInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
            fbInfo.renderPass = renderPass;
            fbInfo.attachmentCount = static_cast<uint32_t>(attachments.size());
            fbInfo.pAttachments = attachments.data();
            fbInfo.width = m_SwapChainExtent.width;
            fbInfo.height = m_SwapChainExtent.height;
            fbInfo.layers = 1;

            if (vkCreateFramebuffer(
                m_Device.logical(),
                &fbInfo,
                nullptr,
                &m_SwapChainFramebuffers[i]) != VK_SUCCESS)
            {
                throw std::runtime_error("failed to create framebuffer!");
            }
        }
    }




    VkSurfaceFormatKHR SwapChain::chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& availableFormats)
    {
        for (const auto& availableFormat : availableFormats) {
            if (availableFormat.format == VK_FORMAT_B8G8R8A8_SRGB && availableFormat.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
                return availableFormat;
            }
        }

        return availableFormats[0];
    }

    VkPresentModeKHR SwapChain::chooseSwapPresentMode(const std::vector<VkPresentModeKHR>& availablePresentModes)
    {
        for (const auto& availablePresentMode : availablePresentModes) {
            if (availablePresentMode == VK_PRESENT_MODE_MAILBOX_KHR) {
                return availablePresentMode;
            }
        }

        return VK_PRESENT_MODE_FIFO_KHR;
    }

    VkExtent2D SwapChain::chooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities)
    {
        if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max()) {
            return capabilities.currentExtent;
        }
        else {
            int width, height;
            glfwGetFramebufferSize(m_Window.get(), &width, &height);

            VkExtent2D actualExtent = {
                static_cast<uint32_t>(width),
                static_cast<uint32_t>(height)
            };

            actualExtent.width = std::clamp(actualExtent.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
            actualExtent.height = std::clamp(actualExtent.height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height);

            return actualExtent;
        }
    }

// Allocate one offscreen color image + view per swapchain image
    void SwapChain::createGBufferResources() {
        size_t count = m_SwapChainImages.size();
        m_GBufferImages.resize(count);
        m_GBufferMemories.resize(count);
        m_GBufferImageViews.resize(count);

        for (size_t i = 0; i < count; i++) {
            // NOTE: Added VK_IMAGE_USAGE_SAMPLED_BIT
            m_Device.createImage(
                m_SwapChainExtent.width,
                m_SwapChainExtent.height,
                m_SwapChainImageFormat,
                VK_IMAGE_TILING_OPTIMAL,
                VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT
                | VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT
                | VK_IMAGE_USAGE_SAMPLED_BIT,   // <— add this
                VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                m_GBufferImages[i],
                m_GBufferMemories[i]
            );
            m_GBufferImageViews[i] = m_Device.createImageView(
                m_GBufferImages[i],
                m_SwapChainImageFormat,
                VK_IMAGE_ASPECT_COLOR_BIT
            );
        }

        // (You can keep or remove the sampler creation—it’s now valid for sampling.)
        VkSamplerCreateInfo samplerInfo{};
        samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
        samplerInfo.magFilter = VK_FILTER_LINEAR;
        samplerInfo.minFilter = VK_FILTER_LINEAR;
        samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        samplerInfo.anisotropyEnable = VK_FALSE;
        samplerInfo.maxAnisotropy = 1.0f;
        samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
        samplerInfo.unnormalizedCoordinates = VK_FALSE;
        samplerInfo.compareEnable = VK_FALSE;
        samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
        samplerInfo.mipLodBias = 0.0f;
        samplerInfo.minLod = 0.0f;
        samplerInfo.maxLod = 0.0f;

        if (vkCreateSampler(
            m_Device.logical(),
            &samplerInfo,
            nullptr,
            &m_GBufferSampler) != VK_SUCCESS)
        {
            throw std::runtime_error("failed to create G-Buffer sampler!");
        }
    }



} // namespace QVR
