#pragma once
#include "Ipass.h"

namespace QVR
{
	class BlitPass : public IPass
	{
	public:
		BlitPass(VulkanContext& context, std::vector<helper::Image*>  inputImages);
		BlitPass(const BlitPass&) = delete;
		BlitPass(BlitPass&&) = delete;
		BlitPass& operator=(const BlitPass&) = delete;
		BlitPass& operator=(BlitPass&&) = delete;
		virtual ~BlitPass();

		void draw(VkCommandBuffer commandBuffer, uint32_t imageIndex) override;
		virtual void swapChainRecreation() override;
		virtual void update(VkCommandBuffer commandBuffer, uint32_t imageIndex) override;
		virtual void freeImages() override;
	private:
		void createPass() override;
		void createPipeline();
		void createDescriptors();
		void writeDescriptors();


		VulkanContext& m_vulkanContext;
		std::vector<descriptors::DescriptorSetLayout*> m_descriptorSetLayouts;
		std::vector<VkDescriptorSet> m_descriptorSets;

		std::vector<helper::Image*> m_inputImages{ nullptr }; // Input image to blit
		helper::Sampler* m_sampler{ nullptr }; // Sampler for images
	};

}

