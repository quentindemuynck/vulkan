// Texture.cpp
#include "Texture.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include <stdexcept>
#include <cstring>
#include <iostream>

namespace QVR {

    Texture::Texture(Device& device)
        : m_Device(device)
    {
    }

    Texture::~Texture() {
        cleanup();
    }

    void Texture::loadFromFile(const std::string& filepath) {
        int texWidth, texHeight, texChannels;
        stbi_uc* pixels = stbi_load(filepath.c_str(), &texWidth, &texHeight, &texChannels, STBI_rgb_alpha);
        if (!pixels)
            throw std::runtime_error("Failed to load texture image: " + filepath);

        VkDeviceSize imageSize = texWidth * texHeight * 4;

        // 1) Create staging buffer + copy pixel data into it
        VkBuffer stagingBuffer;
        VkDeviceMemory stagingMemory;
        m_Device.createBuffer(
            imageSize,
            VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
            stagingBuffer,
            stagingMemory
        );

        void* data;
        vkMapMemory(m_Device.logical(), stagingMemory, 0, imageSize, 0, &data);
        std::memcpy(data, pixels, static_cast<size_t>(imageSize));
        vkUnmapMemory(m_Device.logical(), stagingMemory);
        stbi_image_free(pixels);

        VkCommandBuffer commandBuffer = m_Device.beginSingleTimeCommands();
        // 2) Create the optimal GPU image
        createImage(
            static_cast<uint32_t>(texWidth),
            static_cast<uint32_t>(texHeight),
            VK_FORMAT_R8G8B8A8_SRGB,
            m_Image,
            m_Memory
        );

        // 3) Transition & copy
        transitionImageLayout(
            m_Image,
            VK_FORMAT_R8G8B8A8_SRGB,
            VK_IMAGE_LAYOUT_UNDEFINED,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL
        );
        copyBufferToImage(
            stagingBuffer,
            m_Image,
            static_cast<uint32_t>(texWidth),
            static_cast<uint32_t>(texHeight)
        );
        transitionImageLayout(
            m_Image,
            VK_FORMAT_R8G8B8A8_SRGB,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
        );

		m_Device.endSingleTimeCommands(commandBuffer);

        // 4) Cleanup staging
        vkDestroyBuffer(m_Device.logical(), stagingBuffer, nullptr);
        vkFreeMemory(m_Device.logical(), stagingMemory, nullptr);

        // 5) Create view & sampler
        createImageView(m_Image, m_View);
        createSampler();

        // 6) Fill descriptor
        m_Descriptor.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        m_Descriptor.imageView = m_View;
        m_Descriptor.sampler = m_Sampler;
    }

    VkDescriptorImageInfo Texture::getDescriptorInfo() const {
        return m_Descriptor;
    }

    void Texture::cleanup() {
        if (m_Sampler != VK_NULL_HANDLE) {
            vkDestroySampler(m_Device.logical(), m_Sampler, nullptr);
            m_Sampler = VK_NULL_HANDLE;
        }
        if (m_View != VK_NULL_HANDLE) {
            vkDestroyImageView(m_Device.logical(), m_View, nullptr);
            m_View = VK_NULL_HANDLE;
        }
        if (m_Image != VK_NULL_HANDLE) {
            vkDestroyImage(m_Device.logical(), m_Image, nullptr);
            m_Image = VK_NULL_HANDLE;
        }
        if (m_Memory != VK_NULL_HANDLE) {
            vkFreeMemory(m_Device.logical(), m_Memory, nullptr);
            m_Memory = VK_NULL_HANDLE;
			m_Descriptor = {};
        }
    }


    // private helpers 

    void Texture::createImage(
        uint32_t width,
        uint32_t height,
        VkFormat format,
        VkImage& outImage,
        VkDeviceMemory& outMemory)
    {
        // This will call vkCreateImage, allocate & bind memory for you:
        m_Device.createImage(
            width,
            height,
            format,
            VK_IMAGE_TILING_OPTIMAL,
            VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
            outImage,
            outMemory
        );
    }

    void Texture::createImageView(VkImage image, VkImageView& outView) 
    {
		outView = m_Device.createImageView(
			image,
			VK_FORMAT_R8G8B8A8_SRGB,
			VK_IMAGE_ASPECT_COLOR_BIT
		);
    }

    void Texture::createSampler() 
    {
		VkSamplerCreateInfo samplerInfo{};
		samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
		samplerInfo.magFilter = VK_FILTER_LINEAR;
		samplerInfo.minFilter = VK_FILTER_LINEAR;
		samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
		samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
		samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
		samplerInfo.anisotropyEnable = VK_TRUE;
		samplerInfo.maxAnisotropy = 16.0f;
		samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
		samplerInfo.unnormalizedCoordinates = VK_FALSE;
		samplerInfo.compareEnable = VK_FALSE;
		samplerInfo.compareOp = VK_COMPARE_OP_ALWAYS;
		samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
		if (vkCreateSampler(m_Device.logical(), &samplerInfo, nullptr, &m_Sampler) != VK_SUCCESS) {
			throw std::runtime_error("failed to create texture sampler!");
		}
    }

    void Texture::transitionImageLayout(VkImage image, VkFormat format,
        VkImageLayout oldL, VkImageLayout newL) 
    {
		m_Device.transitionImageLayout(
			image,
			format,
			oldL,
			newL
		);
    }

    void Texture::copyBufferToImage(VkBuffer buffer, VkImage image,
        uint32_t width, uint32_t height) 
    {
        m_Device.copyBufferToImage(buffer, image, width, height);
    }

    void Texture::setLayout(VkImageLayout layout) {
        m_Descriptor.imageLayout = layout;
    }

} // namespace QVR
