// Texture.h
#pragma once
#include <vulkan/vulkan.h>
#include <string>
#include "../src/core/Device.h"

namespace QVR {
    class Texture {
    public:
        Texture(Device& device, VkFormat format = VK_FORMAT_R8G8B8A8_SRGB);
        ~Texture();

        // Load from disk & upload to GPU
        void loadFromFile(const std::string& filepath);

        // Descriptor info for binding in shaders
        VkDescriptorImageInfo getDescriptorInfo() const;

        // Free all Vulkan resources
        void cleanup();

    private:
        Device& m_Device;
        VkImage               m_Image = VK_NULL_HANDLE;
        VkDeviceMemory        m_Memory = VK_NULL_HANDLE;
        VkImageView           m_View = VK_NULL_HANDLE;
        VkSampler             m_Sampler = VK_NULL_HANDLE;
        VkDescriptorImageInfo m_Descriptor{};

        VkFormat m_Format;

        // Helpers for staging, layout transitions
        void createImage(uint32_t w, uint32_t h, VkFormat fmt, VkImage& outImage, VkDeviceMemory& outMemory);
        void createImageView(VkImage image, VkImageView& outView);
        void createSampler();
        void transitionImageLayout(VkImage image, VkFormat fmt, VkImageLayout oldL, VkImageLayout newL);
        void copyBufferToImage(VkBuffer buf, VkImage img, uint32_t w, uint32_t h);
        void setLayout(VkImageLayout layout);

    };
}
