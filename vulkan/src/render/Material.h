// Material.h
#pragma once
#include <vector>
#include <vulkan/vulkan.h>
#include "../src/core/Device.h"
#include "Texture.h"

// For later use
namespace QVR {
    class Material {
    public:
        Material(Device& device, VkDescriptorSetLayout layout);
        ~Material();

        void setIsMetal(bool metal) { m_IsMetal = metal; }
        bool isMetal() { return m_IsMetal; }
        // Attach textures in the order your shaders expect
        void setTextures(const std::vector<Texture*>& textures);
        VkDescriptorSet getDescriptorSet() const;

        void cleanup();

    private:
        VkDescriptorSetLayout m_Layout;
        Device& m_Device;
        VkDescriptorPool      m_Pool = VK_NULL_HANDLE;
        VkDescriptorSet       m_Descriptor = VK_NULL_HANDLE;
        std::vector<Texture*> m_Textures;

        bool m_IsMetal = false;
    };
}
