#pragma once

#include "Ipass.h"
#include "scene.h"
#include "vulkanContext.h"

namespace QVR
{
    class ShadowMapping : public IPass
    {
    public:
        ShadowMapping(VulkanContext& context,
            scene::Scene* scene,
            uint32_t resolution = 2048);
        ShadowMapping(const ShadowMapping&) = delete;
        ShadowMapping(ShadowMapping&&) = delete;
        ShadowMapping& operator=(const ShadowMapping&) = delete;
        ShadowMapping& operator=(ShadowMapping&&) = delete;
        virtual ~ShadowMapping();

        void draw(VkCommandBuffer commandBuffer, uint32_t frameIndex) override;
        void update(VkCommandBuffer commandBuffer, uint32_t frameIndex) override;
        void swapChainRecreation() override;
        void freeImages() override;

        std::vector<helper::Image*> getShadowMap()        const { return m_shadowMap; }
        const scene::LightMatrices& getLightMatrices() const { return m_cachedMatrices; }

    private:
        // Creation helpers
        void createPass() override;
        void createPipeline();
        void createDescriptors();
        void createImages();
        void createBuffers();
        void writeDescriptors();
        void updateDescriptor(VkCommandBuffer commandBuffer, uint32_t frameIndex);

    private:
        VulkanContext& m_vulkanContext;

        // input
        scene::Scene* m_scene{ nullptr };

        // resources
        std::vector<helper::Image*> m_shadowMap{};        // depth-only image (DSA + sampled)

        // descriptor plumbing
        std::vector<descriptors::DescriptorSetLayout*> m_descriptorSetLayouts{};
        std::vector < std::vector<VkDescriptorSet> >                  m_shadowDescriptors{};

        // per-frame buffers 
        std::vector < std::vector<helper::Buffer*>> m_lightVPBuffer{};     // mat4 lightViewProj
        std::vector < std::vector<helper::Buffer*>> m_lightViewBuffer{};  
        std::vector < std::vector<helper::Buffer*>>  m_lightProjBuffer{};   

        // cached data
        scene::LightMatrices m_cachedMatrices{};    // last computed sun matrices
        uint32_t             m_resolution{ 2048 };
    };
}
