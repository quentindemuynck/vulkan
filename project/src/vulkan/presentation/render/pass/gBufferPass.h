#pragma once

#include "Ipass.h"
#include "scene.h"

namespace QVR
{
	class GBufferPass : public IPass
	{
	public:
		GBufferPass(VulkanContext& context, scene::Scene* scene, Camera* camera, helper::Image* depth);
		GBufferPass(const GBufferPass&) = delete;
		GBufferPass(GBufferPass&&) = delete;
		GBufferPass& operator=(const GBufferPass&) = delete;
		GBufferPass& operator=(GBufferPass&&) = delete;
		virtual ~GBufferPass();
		void draw(VkCommandBuffer commandBuffer, uint32_t imageIndex) override;
		virtual void swapChainRecreation() override;
		virtual DepthAccess getDepthAccess() const override { return DepthAccess::ReadOnly; }

		// Getters for outputs
		const std::vector<helper::Image*>& getAlbedoOutputs() const { return m_albedoOutputs; }
		const std::vector<helper::Image*>& getNormalOutputs() const { return m_normalOutputs; }
		const std::vector<helper::Image*>& getRoughnessOutputs() const { return m_roughnessOutputs; }
		const std::vector<helper::Image*>& getMetallicOutputs() const { return m_metallicOutputs; }

		virtual void update(VkCommandBuffer commandBuffer, uint32_t imageIndex) override;
		virtual void freeImages() override;


	private:
		void createPass() override;
		void createPipeline();
		void createDescriptors();
		void createImages();
		void updateImages(VkCommandBuffer commandBuffer, uint32_t imageIndex);
		VulkanContext& m_vulkanContext;
		scene::Scene* m_scene{ nullptr }; // Scene to render
		Camera* m_camera{ nullptr }; // Camera to use for rendering
		std::vector<descriptors::DescriptorSetLayout*> m_descriptorSetLayouts;

		std::vector<helper::Image*> m_albedoOutputs;
		std::vector<helper::Image*> m_normalOutputs;
		std::vector<helper::Image*> m_roughnessOutputs;
		std::vector<helper::Image*> m_metallicOutputs;
	};
}