#pragma once
// Didn't know a proper name for this pass, so I just called it simpleShaderPass
// It is the pass used in the triangle example
#include "Ipass.h"
#include "pipeline.h"
#include "vulkanContext.h"
#include "renderPass.h"
#include "scene.h"
#include "camera.h"

namespace QVR
{
	class SimpleShaderPass : public IPass
	{
	public:
		SimpleShaderPass(VulkanContext& context, scene::Scene* scene, Camera* camera);
		SimpleShaderPass(const SimpleShaderPass&) = delete;
		SimpleShaderPass(SimpleShaderPass&&) = delete;
		SimpleShaderPass& operator=(const SimpleShaderPass&) = delete;
		SimpleShaderPass& operator=(SimpleShaderPass&&) = delete;
		virtual ~SimpleShaderPass();
		void draw(VkCommandBuffer commandBuffer, uint32_t imageIndex) override;

		virtual void swapChainRecreation() override;

	private:
		void createPass() override;
		void createPipeline();
		void createDescriptors();
		void createUniformBuffers();
		void createImages();
		void updateUnirformBuffers(uint32_t currentImage);
		void writeDescriptors(uint32_t currentImage, int currentModel);

		VulkanContext& m_vulkanContext;
		scene::Scene* m_scene{ nullptr }; // Scene to render
		Camera* m_camera{ nullptr }; // Camera to use for rendering
		

		std::vector<descriptors::DescriptorSetLayout*> m_descriptorSetLayouts;
		std::vector<std::vector<helper::Buffer*>> m_MvpBuffers; // Descriptor sets for the pass
		std::vector<VkDescriptorSet> m_MVPDescriptors;
		std::vector<VkDescriptorSet> m_materialDescriptors;

	};
}
