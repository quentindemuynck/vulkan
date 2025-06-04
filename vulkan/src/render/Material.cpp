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

        // 1) Create a tiny pool for exactly textures.size() samplers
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
            &m_Pool) != VK_SUCCESS)
        {
            throw std::runtime_error("failed to create material descriptor pool");
        }

        // 2) Allocate one descriptor set from that pool
        VkDescriptorSetAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
        allocInfo.descriptorPool = m_Pool;
        allocInfo.descriptorSetCount = 1;
        allocInfo.pSetLayouts = &m_Layout;

        if (vkAllocateDescriptorSets(
            m_Device.logical(),
            &allocInfo,
            &m_Descriptor) != VK_SUCCESS)
        {
            throw std::runtime_error("failed to allocate material descriptor set");
        }

        // 3) Write each texture into binding = index
        std::vector<VkWriteDescriptorSet> writes;
        writes.reserve(textures.size());

        for (uint32_t i = 0; i < textures.size(); ++i) {
            VkDescriptorImageInfo dii = textures[i]->getDescriptorInfo();

            VkWriteDescriptorSet w{};
            w.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            w.dstSet = m_Descriptor;
            w.dstBinding = i;  // first texture ? binding 0, second ? binding 1, etc.
            w.dstArrayElement = 0;
            w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            w.descriptorCount = 1;
            w.pImageInfo = &dii;

            writes.push_back(w);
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
        }
    }

} // namespace QVR
