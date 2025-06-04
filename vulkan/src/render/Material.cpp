#include "Material.h"

#include <stdexcept>

namespace QVR {

    Material::Material(Device& device, VkDescriptorSetLayout layout)
        : m_Device(device)
        , m_Layout(layout)
    {
    }

    Material::~Material() {
        vkDestroyDescriptorPool(m_Device.logical(), m_Pool, nullptr);
        for (auto texture : m_Textures)
        {
            delete texture;
            texture = nullptr;
        }
        m_Textures.clear();
    }

    void Material::setTextures(const std::vector<Texture*>& textures) {
        m_Textures = textures;

        // 1) Create the descriptor pool (unchanged)…
        VkDescriptorPoolSize poolSize{};
        poolSize.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        poolSize.descriptorCount = static_cast<uint32_t>(textures.size());

        VkDescriptorPoolCreateInfo poolInfo{};
        poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        poolInfo.poolSizeCount = 1;
        poolInfo.pPoolSizes = &poolSize;
        poolInfo.maxSets = 1;

        if (vkCreateDescriptorPool(
            m_Device.logical(),
            &poolInfo,
            nullptr,
            &m_Pool) != VK_SUCCESS) {
            throw std::runtime_error("failed to create material descriptor pool");
        }

        // 2) Allocate one descriptor set from that pool (unchanged)…
        VkDescriptorSetAllocateInfo allocInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
        allocInfo.descriptorPool = m_Pool;
        allocInfo.descriptorSetCount = 1;
        allocInfo.pSetLayouts = &m_Layout;

        if (vkAllocateDescriptorSets(
            m_Device.logical(),
            &allocInfo,
            &m_Descriptor) != VK_SUCCESS) {
            throw std::runtime_error("failed to allocate material descriptor set");
        }

        // 3) Build an array of VkDescriptorImageInfo that lives until after vkUpdateDescriptorSets:
        std::vector<VkDescriptorImageInfo> imageInfos(textures.size());
        for (size_t i = 0; i < textures.size(); ++i) {
            imageInfos[i] = textures[i]->getDescriptorInfo();
        }

        // 4) Now create the VkWriteDescriptorSet structures, each pointing at imageInfos[i]:
        std::vector<VkWriteDescriptorSet> writes(textures.size());
        for (uint32_t i = 0; i < textures.size(); ++i) {
            writes[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            writes[i].dstSet = m_Descriptor;
            writes[i].dstBinding = i;                  // binding 0..3
            writes[i].dstArrayElement = 0;
            writes[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            writes[i].descriptorCount = 1;
            writes[i].pImageInfo = &imageInfos[i];
            writes[i].pBufferInfo = nullptr;
            writes[i].pTexelBufferView = nullptr;
        }

        // 5) Finally update:
        vkUpdateDescriptorSets(
            m_Device.logical(),
            static_cast<uint32_t>(writes.size()),
            writes.data(),
            0,
            nullptr
        );
    }


    VkDescriptorSet Material::getDescriptorSet() const {
        return m_Descriptor;
    }

    void Material::cleanup() {
        if (m_Pool != VK_NULL_HANDLE) {
            vkDestroyDescriptorPool(m_Device.logical(), m_Pool, nullptr);
            m_Pool = VK_NULL_HANDLE;
        }
    }

} // namespace QVR
