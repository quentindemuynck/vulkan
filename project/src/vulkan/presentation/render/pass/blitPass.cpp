#include  "blitPass.h"
#include "descriptorSets.h"
#include "descriptorWriter.h"

namespace QVR
{
	BlitPass::BlitPass(VulkanContext& context, std::vector<helper::Image*> inputImages)
		:m_vulkanContext(context), m_inputImages(inputImages)
	{
		useSwapchain();
		createPass();
	}

	BlitPass::~BlitPass()
	{
		delete m_sampler;
		m_sampler = nullptr;

		delete m_pipeline;
		m_pipeline = nullptr;

	}

	void BlitPass::freeImages()
	{
		
	}

	void BlitPass::draw(VkCommandBuffer commandBuffer, uint32_t imageIndex)
	{
		if (imageIndex >= m_inputImages.size())
		{
			std::cerr << "Error: Image index out of range in BlitPass::draw." << std::endl;
			return;
		}

		VkDescriptorSet set = m_descriptorSets.at(imageIndex);
		vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
			m_pipeline->getPipelineLayout(), 0, 1, &set, 0, nullptr);
		vkCmdDraw(commandBuffer, 3, 1, 0, 0); 
	}

	void BlitPass::swapChainRecreation()
	{
		IPass::swapChainRecreation();
		writeDescriptors();
		m_renderExtend = m_vulkanContext.getSwapChain()->getSwapChainExtent();

	}

	void BlitPass::update(VkCommandBuffer commandBuffer, uint32_t imageIndex)
	{
		IPass::update(commandBuffer, imageIndex);
		m_renderExtend = m_vulkanContext.getSwapChain()->getSwapChainExtent();

		m_inputImages.at(imageIndex)->cmdTransition(commandBuffer, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
	}

	void BlitPass::createPass()
	{
		createDescriptors();
		createPipeline(); 
		std::cout << "Blit pass created!" << std::endl;
	}

	void BlitPass::createPipeline()
	{
		PipelineSpecifications specs;
		specs.descriptorSetLayouts = m_descriptorSetLayouts;
		specs.depthTest = false;
		specs.depthWrite = false;
		specs.colorAttachmentFormats = { m_vulkanContext.getSwapChain()->getSwapChainImageFormat() };
		specs.stencilFormat = VK_FORMAT_UNDEFINED;
		specs.culling = false;
		specs.vertexInputEnabled = false;

		m_pipeline = new Pipeline(m_vulkanContext.getDeletionQueue(),
			m_vulkanContext.getLogicalDeviceManager()->getLogicalDevice(),
			*m_vulkanContext.getSwapChain(),
			"../shaders/fullscreen.vert.spv", "../shaders/blitPass.frag.spv", specs, "BlitPass");
	}

	void BlitPass::createDescriptors()
	{
		m_sampler = new helper::Sampler(&m_vulkanContext);

		m_descriptorSetLayouts.clear();
		auto& descriptorSetLayout = descriptors::blitSet::Blit(m_vulkanContext);
		m_descriptorSetLayouts.push_back(&descriptorSetLayout);

		m_descriptorSets.clear();
		for (size_t i = 0; i < m_inputImages.size(); ++i)
		{
			VkDescriptorSet descriptorSet = m_vulkanContext.getDescriptorAllocator()->allocateDescriptorSet(descriptorSetLayout);
			m_descriptorSets.push_back(descriptorSet);
		}

		writeDescriptors();
	}

	void BlitPass::writeDescriptors()
	{
		auto& descriptorSetLayout = descriptors::blitSet::Blit(m_vulkanContext);
		m_descriptorSetLayouts.push_back(&descriptorSetLayout);

		for (size_t i = 0; i < m_inputImages.size(); ++i)
		{
			descriptors::DescriptorWriter writer{ descriptorSetLayout, m_vulkanContext.getLogicalDeviceManager(), m_vulkanContext.getPhysicalDeviceManager()->getVulkanLimits() };
			writer.writeImage(descriptors::blitSet::inputImage, *m_inputImages[i], m_sampler->getSampler(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
			writer.update(m_descriptorSets.at(i), descriptorSetLayout.getDescription());
		}
	}
}
