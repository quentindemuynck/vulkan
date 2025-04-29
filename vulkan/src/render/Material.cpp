// Material.cpp
#include "Material.h"
#include <stdexcept>

namespace QVR {

    Material::Material(Device& device, VkDescriptorSetLayout layout)
        : m_Device(device)
    {
        // 1) Create a descriptor pool large enough for N combined image samplers
        VkDescriptorPoolSize poolSize{};
        poolSize.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        poolSize.descriptorCount = 16; // adjust max number of textures

        VkDescriptorPoolCreateInfo poolInfo{};
        poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        poolInfo.poolSizeCount = 1;
        poolInfo.pPoolSizes = &poolSize;
        poolInfo.maxSets = 1;

        if (vkCreateDescriptorPool(m_Device.logical(), &poolInfo, nullptr, &m_Pool) != VK_SUCCESS)
            throw std::runtime_error("Failed to create descriptor pool for Material");

        // 2) Allocate one set
        VkDescriptorSetAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
        allocInfo.descriptorPool = m_Pool;
        allocInfo.descriptorSetCount = 1;
        allocInfo.pSetLayouts = &layout;

        if (vkAllocateDescriptorSets(m_Device.logical(), &allocInfo, &m_Descriptor) != VK_SUCCESS)
            throw std::runtime_error("Failed to allocate descriptor set for Material");
    }

    Material::~Material() {
        cleanup();
    }

    void Material::setTextures(const std::vector<Texture*>& textures) {
        m_Textures = textures;
        std::vector<VkWriteDescriptorSet> writes;
        writes.reserve(textures.size());

        for (uint32_t i = 0; i < textures.size(); ++i) {
            auto info = textures[i]->getDescriptorInfo();

            VkWriteDescriptorSet wd{};
            wd.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            wd.dstSet = m_Descriptor;             // that was allocated from the _Textures_ layout
            wd.dstBinding = i;                        // matches binding in that layout
            wd.dstArrayElement = 0;
            wd.descriptorCount = 1;
            wd.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            wd.pImageInfo = &info;                    // now valid!

            writes.push_back(wd);
        }

        vkUpdateDescriptorSets(
            m_Device.logical(),
            static_cast<uint32_t>(writes.size()),
            writes.data(),
            0, nullptr
        );
    }



    VkDescriptorSet Material::getDescriptorSet() const {
        return m_Descriptor;
    }

    void Material::cleanup() {
        if (m_Pool != VK_NULL_HANDLE) {
            vkDestroyDescriptorPool(m_Device.logical(), m_Pool, nullptr);
            m_Pool = VK_NULL_HANDLE;
            m_Descriptor = VK_NULL_HANDLE;
        }
    }

} // namespace QVR
