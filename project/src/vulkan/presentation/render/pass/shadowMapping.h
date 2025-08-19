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
        helper::Sampler* getCompareSampler()   const { return m_compareSampler; }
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
        helper::Sampler* m_compareSampler{ nullptr };   // comparison sampler for PCF

        // descriptor plumbing
        std::vector<descriptors::DescriptorSetLayout*> m_descriptorSetLayouts{};
        std::vector < std::vector<VkDescriptorSet> >                  m_shadowDescriptors{};

        // per-frame buffers (light VP, optionally view/proj separately)
        std::vector < std::vector<helper::Buffer*>> m_lightVPBuffer{};     // mat4 lightViewProj
        std::vector < std::vector<helper::Buffer*>> m_lightViewBuffer{};   // optional: mat4
        std::vector < std::vector<helper::Buffer*>>  m_lightProjBuffer{};   // optional: mat4

        // cached data
        scene::LightMatrices m_cachedMatrices{};    // last computed sun matrices
        uint32_t             m_resolution{ 2048 };
    };
}
