#include "equirectToCubePass.h"
#include "descriptorSets.h"
#include "descriptorWriter.h"

namespace QVR
{
	EquirectToCubePass::EquirectToCubePass(VulkanContext& context, helper::Image* equirectInput, uint32_t faceSize, const std::string& fragShader,
		VkFormat cubeFormat)
			:m_vulkanContext(context) , m_equirectInput(equirectInput), m_faceSize(faceSize), m_cubeFormat(cubeFormat), m_fragmentShaderPath(fragShader)
	{

		createPass();
	}

	EquirectToCubePass::~EquirectToCubePass()
	{
		delete m_cubeMap;
		m_cubeMap = nullptr;

		delete m_sampler;
		m_sampler = nullptr;

		delete m_pipeline;
		m_pipeline = nullptr;
	}

	void EquirectToCubePass::draw(VkCommandBuffer commandBuffer, uint32_t imageIndex)
	{
	}

	void EquirectToCubePass::freeImages()
	{
		IPass::freeImages();
		m_cubeMap->destroyImageAndAllocNow();
	}

	RenderTargetPlan EquirectToCubePass::offscreenTarget() const
	{
		RenderTargetPlan p;
		p.image = m_cubeMap;                       
		p.layers = 6;                               
		p.extent = { m_faceSize, m_faceSize };
		p.writeLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		p.finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		p.clearValue = { { {0.f, 0.f, 0.f, 1.f} } };
		p.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		return p;
	}

	void EquirectToCubePass::record(VkCommandBuffer cmd, uint32_t face)
	{
		vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipeline->getPipeline());

		VkDescriptorSet set = m_convertDescriptors;
		vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
			m_pipeline->getPipelineLayout(), 0, 1, &set, 0, nullptr);

		struct Push
		{
			int face;
			int faceSize;
		} pc{ int(face), int(m_faceSize)};
		vkCmdPushConstants(cmd, m_pipeline->getPipelineLayout(),
			VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(Push), &pc);

		vkCmdDraw(cmd, 3, 1, 0, 0);
	}

	void EquirectToCubePass::createPass()
	{
		createImages();
		createDescriptors();
		writeDescriptors();
		createPipeline();
		std::cout << "EquirectToCube pass created!" << std::endl;
	}

	void EquirectToCubePass::createImages()
	{
		m_cubeMap = new helper::Image(&m_vulkanContext, helper::ImageType::CubeMap, helper::ImageUsageFlags::ColorAttachment |
			helper::ImageUsageFlags::Sampled, glm::vec2(m_faceSize, m_faceSize), true, m_cubeFormat);

			m_sampler = new helper::Sampler(&m_vulkanContext);

			m_cubeMap->createView();
			m_cubeMap->createFaceViews();
	}

	void EquirectToCubePass::createDescriptors()
	{
		auto& descriptorLayout = descriptors::equirectToCubeSet::EquirectToCubeSet(m_vulkanContext);
		m_descriptorSetLayouts = &descriptorLayout;

		m_convertDescriptors = m_vulkanContext.getDescriptorAllocator()->allocateDescriptorSet(descriptorLayout);

	}

	void EquirectToCubePass::writeDescriptors()
	{
		descriptors::DescriptorWriter writer{ *m_descriptorSetLayouts, m_vulkanContext.getLogicalDeviceManager(), m_vulkanContext.getPhysicalDeviceManager()->getVulkanLimits() };
		writer.writeImage(descriptors::equirectToCubeSet::imageToConvert, *m_equirectInput, m_sampler->getSampler(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
		writer.update(m_convertDescriptors, m_descriptorSetLayouts->getDescription());
	}

	void EquirectToCubePass::createPipeline()
	{
		PipelineSpecifications specs;
		std::vector<descriptors::DescriptorSetLayout*> layouts;
		layouts.push_back(m_descriptorSetLayouts);

		specs.descriptorSetLayouts = layouts;
		specs.depthTest = false;
		specs.depthWrite = false; 
		specs.colorAttachmentFormats = { m_cubeMap->getFormat() };

		specs.culling = false;
		specs.stencilFormat = VK_FORMAT_UNDEFINED;
		specs.vertexInputEnabled = false;

		VkPushConstantRange range{};
		range.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
		range.offset = 0;
		range.size = sizeof(int) * 2; 
		specs.pushConstantRanges = { range };

		m_pipeline = new Pipeline(
			m_vulkanContext.getDeletionQueue(),
			m_vulkanContext.getLogicalDeviceManager()->getLogicalDevice(),
			*m_vulkanContext.getSwapChain(),
			"../shaders/fullscreen.vert.spv", m_fragmentShaderPath,
			specs,
			"EquirectToCubePass");
	}
}
