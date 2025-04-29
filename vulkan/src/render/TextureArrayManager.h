// TextureArrayManager.h
#pragma once

#include <vulkan/vulkan.h>
#include <vector>
#include <string>
#include "../core/Device.h"

namespace QVR {

    class TextureArrayManager {
    public:
        TextureArrayManager(Device& device);
        ~TextureArrayManager();

        void loadTextures(const std::vector<std::string>& texturePaths);
        void cleanup();

        VkDescriptorImageInfo getImageInfo(uint32_t index) const;
        const std::vector<VkDescriptorImageInfo>& getImageInfos() const { return m_ImageInfos; }

    private:
        void createTextureImage(const std::string& path, VkImage& image, VkDeviceMemory& imageMemory);
        void createTextureImageView(VkImage image, VkImageView& imageView);
        void createTextureSampler();

        void transitionImageLayout(VkImage image, VkFormat format, VkImageLayout oldLayout, VkImageLayout newLayout);
        void copyBufferToImage(VkBuffer buffer, VkImage image, uint32_t width, uint32_t height);

        Device& m_Device;

        std::vector<VkImage> m_Images;
        std::vector<VkDeviceMemory> m_ImageMemories;
        std::vector<VkImageView> m_ImageViews;
        std::vector<VkDescriptorImageInfo> m_ImageInfos;

        VkSampler m_Sampler;
    };

} // namespace QVR