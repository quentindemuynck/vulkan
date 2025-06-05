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
        createHDRResources();
        createGBufferResources();
        createImageViews();

    }


    SwapChain::~SwapChain()
    {
        cleanup();
    }

    void SwapChain::cleanup()
    {
        // 1) Destroy the shared G-Buffer sampler
        vkDestroySampler(m_Device.logical(),
            m_GBufferSampler,
            nullptr);

        vkDestroySampler(m_Device.logical(), m_HDRSampler, nullptr);

        // 2) Destroy all framebuffers
        for (auto framebuffer : m_SwapChainFramebuffers) {
            vkDestroyFramebuffer(m_Device.logical(), framebuffer, nullptr);
        }
        m_SwapChainFramebuffers.clear();

        // 3) Destroy swapchain image?views
        for (auto imageView : m_SwapChainImageViews) {
            vkDestroyImageView(m_Device.logical(), imageView, nullptr);
        }
        m_SwapChainImageViews.clear();

        //
        // 4) Destroy each of the FOUR G-Buffer attachments:
        //
        // Albedo
        for (size_t i = 0; i < m_GBufferAlbedoImageViews.size(); ++i) {
            vkDestroyImageView(m_Device.logical(), m_GBufferAlbedoImageViews[i], nullptr);
        }
        for (size_t i = 0; i < m_GBufferAlbedoImages.size(); ++i) {
            vkDestroyImage(m_Device.logical(), m_GBufferAlbedoImages[i], nullptr);
            vkFreeMemory(m_Device.logical(), m_GBufferAlbedoMemories[i], nullptr);
        }
        m_GBufferAlbedoImageViews.clear();
        m_GBufferAlbedoImages.clear();
        m_GBufferAlbedoMemories.clear();

        // Normal
        for (size_t i = 0; i < m_GBufferNormalImageViews.size(); ++i) {
            vkDestroyImageView(m_Device.logical(), m_GBufferNormalImageViews[i], nullptr);
        }
        for (size_t i = 0; i < m_GBufferNormalImages.size(); ++i) {
            vkDestroyImage(m_Device.logical(), m_GBufferNormalImages[i], nullptr);
            vkFreeMemory(m_Device.logical(), m_GBufferNormalMemories[i], nullptr);
        }
        m_GBufferNormalImageViews.clear();
        m_GBufferNormalImages.clear();
        m_GBufferNormalMemories.clear();

        for (size_t i = 0; i < m_GBufferMetallicImageViews.size(); ++i) {
            vkDestroyImageView(m_Device.logical(), m_GBufferMetallicImageViews[i], nullptr);
        }
        for (size_t i = 0; i < m_GBufferMetallicImages.size(); ++i) {
            vkDestroyImage(m_Device.logical(), m_GBufferMetallicImages[i], nullptr);
            vkFreeMemory(m_Device.logical(), m_GBufferMetallicMemories[i], nullptr);
        }
        m_GBufferMetallicImageViews.clear();
        m_GBufferMetallicImages.clear();
        m_GBufferMetallicMemories.clear();

        for (size_t i = 0; i < m_GBufferRoughnessImageViews.size(); ++i) {
            vkDestroyImageView(m_Device.logical(), m_GBufferRoughnessImageViews[i], nullptr);
        }
        for (size_t i = 0; i < m_GBufferRoughnessImages.size(); ++i) {
            vkDestroyImage(m_Device.logical(), m_GBufferRoughnessImages[i], nullptr);
            vkFreeMemory(m_Device.logical(), m_GBufferRoughnessMemories[i], nullptr);
        }
        m_GBufferRoughnessImageViews.clear();
        m_GBufferRoughnessImages.clear();
        m_GBufferRoughnessMemories.clear();

        for (size_t i = 0; i < m_HDRImageViews.size(); ++i) {
            vkDestroyImageView(m_Device.logical(), m_HDRImageViews[i], nullptr);
        }
        for (size_t i = 0; i < m_HDRImages.size(); ++i) {
            vkDestroyImage(m_Device.logical(), m_HDRImages[i], nullptr);
            vkFreeMemory(m_Device.logical(), m_HDRImageMemories[i], nullptr);
        }
        m_HDRImageViews.clear();
        m_HDRImages.clear();
        m_HDRImageMemories.clear();

        // 5) Finally, destroy the swapchain itself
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

            // 1) destroy old normal framebuffers & image?views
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
        // We should have exactly as many framebuffers as there are swapchain?backbuffers:
        m_SwapChainFramebuffers.resize(m_SwapChainImageViews.size());

        for (size_t i = 0; i < m_SwapChainImageViews.size(); i++) {
            // Sanity?check: make sure we have allocated all four G?Buffer images for this index:
            assert(i < m_GBufferAlbedoImageViews.size());
            assert(i < m_GBufferNormalImageViews.size());
            assert(i < m_GBufferMetallicImageViews.size());
            assert(i < m_GBufferRoughnessImageViews.size());

            //
            // Build a 6element VkImageView array in the SAME ORDER as our RenderPass attachments
            std::array<VkImageView, 7> attachments = {
                m_SwapChainImageViews[i],            // [0] swapchain color
                m_GBufferAlbedoImageViews[i],        // [1] GBuffer: Albedo
                m_GBufferNormalImageViews[i],        // [2] GBuffer: Normal
                m_GBufferMetallicImageViews[i],      // [3] GBuffer: Metallic
                m_GBufferRoughnessImageViews[i],     // [4] GBuffer: Roughness
                *m_pDepthImageView,                   // [5] depthstencil
                m_HDRImageViews[i]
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

// Allocate one offscreen normal image + view per swapchain image
    void SwapChain::createGBufferResources()
    {
        // How many swapchain-back buffers do we have?
        const size_t count = m_SwapChainImages.size();

        //
        // Resize each of our four G-Buffer lists so we can fill them per-swap-image:
        //
        m_GBufferAlbedoImages.resize(count);
        m_GBufferAlbedoMemories.resize(count);
        m_GBufferAlbedoImageViews.resize(count);

        m_GBufferNormalImages.resize(count);
        m_GBufferNormalMemories.resize(count);
        m_GBufferNormalImageViews.resize(count);

        m_GBufferMetallicImages.resize(count);
        m_GBufferMetallicMemories.resize(count);
        m_GBufferMetallicImageViews.resize(count);

        m_GBufferRoughnessImages.resize(count);
        m_GBufferRoughnessMemories.resize(count);
        m_GBufferRoughnessImageViews.resize(count);


        VkFormat gbufferFormat = m_SwapChainImageFormat;
        VkExtent2D extent = m_SwapChainExtent;

        for (size_t i = 0; i < count; i++)
        {
  
            // 1) CREATE ALBEDO IMAGE
            m_Device.createImage(
                extent.width,
                extent.height,
                gbufferFormat,
                VK_IMAGE_TILING_OPTIMAL,
                VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT
                | VK_IMAGE_USAGE_SAMPLED_BIT
                | VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT,
                VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                m_GBufferAlbedoImages[i],
                m_GBufferAlbedoMemories[i]
            );
            m_GBufferAlbedoImageViews[i] = m_Device.createImageView(
                m_GBufferAlbedoImages[i],
                gbufferFormat,
                VK_IMAGE_ASPECT_COLOR_BIT
            );


            // 2) CREATE NORMAL IMAGE
            m_Device.createImage(
                extent.width,
                extent.height,
                VK_FORMAT_R8G8B8A8_UNORM,
                VK_IMAGE_TILING_OPTIMAL,
                VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT
                | VK_IMAGE_USAGE_SAMPLED_BIT
                | VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT,
                VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                m_GBufferNormalImages[i],
                m_GBufferNormalMemories[i]
            );
            m_GBufferNormalImageViews[i] = m_Device.createImageView(
                m_GBufferNormalImages[i],
                VK_FORMAT_R8G8B8A8_UNORM,
                VK_IMAGE_ASPECT_COLOR_BIT
            );


            // 3) CREATE METALLIC IMAGE
            m_Device.createImage(
                extent.width,
                extent.height,
                gbufferFormat,
                VK_IMAGE_TILING_OPTIMAL,
                VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT
                | VK_IMAGE_USAGE_SAMPLED_BIT
                | VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT,
                VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                m_GBufferMetallicImages[i],
                m_GBufferMetallicMemories[i]
            );
            m_GBufferMetallicImageViews[i] = m_Device.createImageView(
                m_GBufferMetallicImages[i],
                gbufferFormat,
                VK_IMAGE_ASPECT_COLOR_BIT
            );

            // 4) CREATE ROUGHNESS IMAGE
            m_Device.createImage(
                extent.width,
                extent.height,
                gbufferFormat,
                VK_IMAGE_TILING_OPTIMAL,
                VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT
                | VK_IMAGE_USAGE_SAMPLED_BIT
                | VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT,
                VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                m_GBufferRoughnessImages[i],
                m_GBufferRoughnessMemories[i]
            );
            m_GBufferRoughnessImageViews[i] = m_Device.createImageView(
                m_GBufferRoughnessImages[i],
                gbufferFormat,
                VK_IMAGE_ASPECT_COLOR_BIT
            );
        }


        // 5) CREATE A SINGLE SAMPLER TO BE SHARED BY ALL FOUR ATTACHMENTS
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
            &m_GBufferSampler
        ) != VK_SUCCESS)
        {
            throw std::runtime_error("failed to create G-Buffer sampler!");
        }
    }

    void SwapChain::createHDRResources()
    {
        const size_t count = m_SwapChainImages.size();

        m_HDRImages.resize(count);
        m_HDRImageMemories.resize(count);
        m_HDRImageViews.resize(count);


        VkFormat gbufferFormat = m_SwapChainImageFormat;
        VkExtent2D extent = m_SwapChainExtent;

        for (size_t i = 0; i < count; i++)
        {

            
            m_Device.createImage(
                extent.width,
                extent.height,
                VK_FORMAT_R16G16B16A16_SFLOAT,
                VK_IMAGE_TILING_OPTIMAL,
                VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT
                | VK_IMAGE_USAGE_SAMPLED_BIT
                | VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT,
                VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                m_HDRImages[i],
                m_HDRImageMemories[i]
            );
            m_HDRImageViews[i] = m_Device.createImageView(
                m_HDRImages[i],
                VK_FORMAT_R16G16B16A16_SFLOAT,
                VK_IMAGE_ASPECT_COLOR_BIT
            );
        }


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
            &m_HDRSampler
        ) != VK_SUCCESS)
        {
            throw std::runtime_error("failed to create HDR sampler!");
        }
    }
} // namespace QVR
