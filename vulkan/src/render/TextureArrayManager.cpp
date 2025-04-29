// TextureArrayManager.cpp
#include "TextureArrayManager.h"
#include "stb_image.h"
#include <stdexcept>
#include <cstring>
#include <iostream>

namespace QVR {

    TextureArrayManager::TextureArrayManager(Device& device)
        : m_Device(device)
    {
        createTextureSampler();
    }

    TextureArrayManager::~TextureArrayManager() {
        cleanup();
    }

    void TextureArrayManager::loadTextures(const std::vector<std::string>& texturePaths) {
        for (const auto& path : texturePaths) {
            VkImage image;
            VkDeviceMemory imageMemory;
            VkImageView imageView;

            try {
                createTextureImage(path, image, imageMemory);
                createTextureImageView(image, imageView);
            }
            catch (const std::exception& e) {
                std::cerr << "Failed to load texture " << path << ": " << e.what() << std::endl;
                continue; // Skip to next texture
            }

            VkDescriptorImageInfo imageInfo{};
            imageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            imageInfo.imageView = imageView;
            imageInfo.sampler = m_Sampler;

            m_Images.push_back(image);
            m_ImageMemories.push_back(imageMemory);
            m_ImageViews.push_back(imageView);
            m_ImageInfos.push_back(imageInfo);
        }
    }

    void TextureArrayManager::cleanup() {
        for (auto view : m_ImageViews) {
            vkDestroyImageView(m_Device.logical(), view, nullptr);
        }
        for (auto image : m_Images) {
            vkDestroyImage(m_Device.logical(), image, nullptr);
        }
        for (auto memory : m_ImageMemories) {
            vkFreeMemory(m_Device.logical(), memory, nullptr);
        }
        vkDestroySampler(m_Device.logical(), m_Sampler, nullptr);

        m_Images.clear();
        m_ImageViews.clear();
        m_ImageMemories.clear();
        m_ImageInfos.clear();
    }

    VkDescriptorImageInfo TextureArrayManager::getImageInfo(uint32_t index) const {
        if (index >= m_ImageInfos.size()) throw std::out_of_range("Invalid texture index");
        return m_ImageInfos[index];
    }

    void TextureArrayManager::createTextureImage(const std::string& path, VkImage& image, VkDeviceMemory& imageMemory) {
        std::cout << "Queue handle used in endSingleTimeCommands: " << m_Device.graphicsQueue() << std::endl;

        int texWidth, texHeight, texChannels;
        stbi_uc* pixels = stbi_load(path.c_str(), &texWidth, &texHeight, &texChannels, STBI_rgb_alpha);
        VkDeviceSize imageSize = texWidth * texHeight * 4;

        if (!pixels) throw std::runtime_error("failed to load texture image: " + path);

        VkBuffer stagingBuffer;
        VkDeviceMemory stagingBufferMemory;
        m_Device.createBuffer(imageSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, stagingBuffer, stagingBufferMemory);

        void* data;
        vkMapMemory(m_Device.logical(), stagingBufferMemory, 0, imageSize, 0, &data);
        memcpy(data, pixels, static_cast<size_t>(imageSize));
        vkUnmapMemory(m_Device.logical(), stagingBufferMemory);

        stbi_image_free(pixels);

        m_Device.createImage(texWidth, texHeight, VK_FORMAT_R8G8B8A8_SRGB,
            VK_IMAGE_TILING_OPTIMAL,
            VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, image, imageMemory);

        VkCommandBuffer commandBuffer = m_Device.beginSingleTimeCommands();

        VkImageMemoryBarrier barrier{};
        barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.image = image;
        barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        barrier.subresourceRange.baseMipLevel = 0;
        barrier.subresourceRange.levelCount = 1;
        barrier.subresourceRange.baseArrayLayer = 0;
        barrier.subresourceRange.layerCount = 1;
        barrier.srcAccessMask = 0;
        barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;

        std::cout << "Transitioning image to TRANSFER_DST_OPTIMAL\n";

        vkCmdPipelineBarrier(
            commandBuffer,
            VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
            0,
            0, nullptr,
            0, nullptr,
            1, &barrier
        );

        std::cout << "Copying buffer to image\n";

        m_Device.transitionImageLayout(image, VK_FORMAT_R8G8B8A8_SRGB,
            VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);

        m_Device.copyBufferToImage(stagingBuffer, image, static_cast<uint32_t>(texWidth), static_cast<uint32_t>(texHeight));

        m_Device.transitionImageLayout(image, VK_FORMAT_R8G8B8A8_SRGB,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

        barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;

        vkCmdPipelineBarrier(
            commandBuffer,
            VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
            0,
            0, nullptr,
            0, nullptr,
            1, &barrier
        );

        std::cout << "Transitioning image to SHADER_READ_ONLY_OPTIMAL\n";
        m_Device.endSingleTimeCommands(commandBuffer);

        vkDestroyBuffer(m_Device.logical(), stagingBuffer, nullptr);
        vkFreeMemory(m_Device.logical(), stagingBufferMemory, nullptr);
    }

    void TextureArrayManager::createTextureImageView(VkImage image, VkImageView& imageView) {
        imageView = m_Device.createImageView(image, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_ASPECT_COLOR_BIT);
    }

    void TextureArrayManager::createTextureSampler() {
        VkSamplerCreateInfo samplerInfo{};
        samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
        samplerInfo.magFilter = VK_FILTER_LINEAR;
        samplerInfo.minFilter = VK_FILTER_LINEAR;
        samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        samplerInfo.anisotropyEnable = VK_TRUE;
        samplerInfo.maxAnisotropy = 16;
        samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
        samplerInfo.unnormalizedCoordinates = VK_FALSE;
        samplerInfo.compareEnable = VK_FALSE;
        samplerInfo.compareOp = VK_COMPARE_OP_ALWAYS;
        samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;

        if (vkCreateSampler(m_Device.logical(), &samplerInfo, nullptr, &m_Sampler) != VK_SUCCESS) {
            throw std::runtime_error("failed to create texture sampler!");
        }
    }

    void TextureArrayManager::transitionImageLayout(VkImage image, VkFormat format, VkImageLayout oldLayout, VkImageLayout newLayout) {
        m_Device.transitionImageLayout(image, format, oldLayout, newLayout);
    }

    void TextureArrayManager::copyBufferToImage(VkBuffer buffer, VkImage image, uint32_t width, uint32_t height) {
        m_Device.copyBufferToImage(buffer, image, width, height);
    }

} // namespace QVR
