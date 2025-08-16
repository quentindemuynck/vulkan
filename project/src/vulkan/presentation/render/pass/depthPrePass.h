#pragma once

#include "Ipass.h"
#include "scene.h"

namespace QVR
{
	class DepthPrePass : public IPass
	{
	public:
		DepthPrePass(VulkanContext& context, scene::Scene* scene, Camera* camera);
		DepthPrePass(const DepthPrePass&) = delete;
		DepthPrePass(DepthPrePass&&) = delete;
		DepthPrePass& operator=(const DepthPrePass&) = delete;
		DepthPrePass& operator=(DepthPrePass&&) = delete;
		virtual ~DepthPrePass();
		void draw(VkCommandBuffer commandBuffer, uint32_t imageIndex) override;
		virtual void swapChainRecreation() override;
		virtual void update(VkCommandBuffer commandBuffer, uint32_t imageIndex) override;
		virtual void freeImages() override;


	private:
		void createPass() override;
		void createPipeline();
		void createDescriptors();
		void createImages();

		VulkanContext& m_vulkanContext;
		scene::Scene* m_scene{ nullptr }; 
		Camera* m_camera{ nullptr }; 
		std::vector<descriptors::DescriptorSetLayout*> m_descriptorSetLayouts;
	};
}
