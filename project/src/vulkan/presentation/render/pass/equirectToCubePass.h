#pragma once

#include "Ipass.h"
#include "vulkanContext.h"

namespace QVR
{
	class EquirectToCubePass : public IPass
	{
	public:
		EquirectToCubePass(VulkanContext& context,
			helper::Image* equirectInput,
			uint32_t faceSize,
			const std::string& fragShader,
			VkFormat cubeFormat = VK_FORMAT_R32G32B32A32_SFLOAT);

		EquirectToCubePass(const EquirectToCubePass&) = delete;
		EquirectToCubePass(EquirectToCubePass&&) = delete;
		EquirectToCubePass& operator=(const EquirectToCubePass&) = delete;
		EquirectToCubePass& operator=(EquirectToCubePass&&) = delete;
		virtual ~EquirectToCubePass();


		void draw(VkCommandBuffer commandBuffer, uint32_t imageIndex) override;
		virtual void swapChainRecreation() override {}
		virtual DepthAccess getDepthAccess() const override { return DepthAccess::None; }
		virtual void update(VkCommandBuffer commandBuffer, uint32_t imageIndex) override {}


		helper::Image* getCubeImage() const { return m_cubeMap; }
		virtual void freeImages() override;

		bool hasOffscreenPlan() const override { return true; }
		RenderTargetPlan offscreenTarget() const override;
		void record(VkCommandBuffer cmd, uint32_t face) override;

	private:
		// Build all resources for the pass
		void createPass() override;
		void createImages();
		void createDescriptors();
		void writeDescriptors();
		void createPipeline();

		VulkanContext& m_vulkanContext;

		// Input
		helper::Image* m_equirectInput{ nullptr };

		// Output
		helper::Image* m_cubeMap{ nullptr };

		// Sampling the input
		helper::Sampler* m_sampler{ nullptr };

		// Descriptor sets & layouts
		descriptors::DescriptorSetLayout* m_descriptorSetLayouts;
		VkDescriptorSet m_convertDescriptors;

		// Output properties
		uint32_t m_faceSize{ 1024 };
		VkFormat m_cubeFormat{ VK_FORMAT_R16G16B16A16_SFLOAT };

		std::string m_fragmentShaderPath;
	};
}
