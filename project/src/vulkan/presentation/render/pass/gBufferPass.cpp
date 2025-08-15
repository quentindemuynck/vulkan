#include "gBufferPass.h"

namespace QVR
{
	GBufferPass::GBufferPass(VulkanContext& context, scene::Scene* scene, Camera* camera, helper::Image* depth)
		: m_vulkanContext(context), m_scene(scene), m_camera(camera)
	{
		m_depth = depth;
		createPass();
	}

	GBufferPass::~GBufferPass()
	{
	}

	void GBufferPass::draw(VkCommandBuffer commandBuffer, uint32_t imageIndex)
	{
		for (auto& model : m_scene->getModels())
		{
			if (model)
			{
				VkDescriptorSet mvpSet = model->getMvpSet(imageIndex);
				vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
					m_pipeline->getPipelineLayout(), 0, 1, &mvpSet, 0, nullptr);

				VkDescriptorSet materialSet = model->getMaterial()->getDescriptorSet();
				vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
					m_pipeline->getPipelineLayout(), 1, 1, &materialSet, 0, nullptr);

				model->draw(commandBuffer, m_pipeline);
			}
			else
			{
				std::cerr << "Warning: Encountered a null model in the scene." << std::endl;
			}
		}
	}

	void GBufferPass::swapChainRecreation()
	{
		for (auto& image : m_albedoOutputs) {
			image->destroy();
			delete image;
		}
		m_albedoOutputs.clear();
		for (auto& image : m_normalOutputs) {
			image->destroy();
			delete image;
		}
		m_normalOutputs.clear();
		for (auto& image : m_roughnessOutputs) {
			image->destroy();
			delete image;
		}
		m_roughnessOutputs.clear();
		for (auto& image : m_metallicOutputs) {
			image->destroy();
			delete image;
		}
		m_metallicOutputs.clear();
		createImages();
	}

	void GBufferPass::createPass()
	{
		createImages();
		createDescriptors();
		createPipeline();
		std::cout << "GBuffer pass created!" << std::endl;
	}

	void GBufferPass::createPipeline()
	{
		PipelineSpecifications specs;
		specs.descriptorSetLayouts = m_descriptorSetLayouts;
		specs.depthTest = true;
		specs.depthWrite = false; // prepass does this it uses the depth tho
		specs.colorAttachmentFormats = { m_albedoOutputs.at(0)->getFormat(),
										 m_normalOutputs.at(0)->getFormat(),
										 m_roughnessOutputs.at(0)->getFormat(),
										 m_metallicOutputs.at(0)->getFormat() };

		specs.depthFormat = m_depth->getFormat();
		specs.stencilFormat = VK_FORMAT_UNDEFINED;

		m_pipeline = new Pipeline(
			m_vulkanContext.getDeletionQueue(),
			m_vulkanContext.getLogicalDeviceManager()->getLogicalDevice(),
			*m_vulkanContext.getSwapChain(),
			"../shaders/gBufferPass.vert.spv", "../shaders/gBufferPass.frag.spv",
			specs,
			"GBufferPass");
	}

	void GBufferPass::createDescriptors()
	{
		auto& mvpLayout = descriptors::MVPSet::MVP(m_vulkanContext);
		m_descriptorSetLayouts.push_back(&mvpLayout);

		auto& materialLayout = descriptors::materialSet::Material(m_vulkanContext);
		m_descriptorSetLayouts.push_back(&materialLayout);
	}

	void GBufferPass::createImages()
	{
		std::vector<ImageInput> albedoInputs;
		std::vector<ImageInput> normalInputs;
		std::vector<ImageInput> roughnessInputs;
		std::vector<ImageInput> metallicInputs;

		for (int i = 0; i < m_vulkanContext.getSwapChain()->getSwapChainImages().size(); ++i)
		{
			glm::vec2 size = { m_vulkanContext.getSwapChain()->getSwapChainExtent().width, m_vulkanContext.getSwapChain()->getSwapChainExtent().height };
			m_albedoOutputs.push_back(new helper::Image(&m_vulkanContext, helper::ImageType::Color, helper::ImageUsageFlags::ColorAttachment | helper::ImageUsageFlags::Sampled, size));
			m_albedoOutputs.back()->createView();
			albedoInputs.push_back({ m_albedoOutputs.back(), VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL });

			m_normalOutputs.push_back(new helper::Image(&m_vulkanContext, helper::ImageType::Color, helper::ImageUsageFlags::ColorAttachment | helper::ImageUsageFlags::Sampled, size, false, VK_FORMAT_R8G8B8A8_UNORM));
			m_normalOutputs.back()->createView();
			normalInputs.push_back({ m_normalOutputs.back(), VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL });

			m_roughnessOutputs.push_back(new helper::Image(&m_vulkanContext, helper::ImageType::Color, helper::ImageUsageFlags::ColorAttachment | helper::ImageUsageFlags::Sampled, size));
			m_roughnessOutputs.back()->createView();
			roughnessInputs.push_back({ m_roughnessOutputs.back(), VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL });

			m_metallicOutputs.push_back(new helper::Image(&m_vulkanContext, helper::ImageType::Color, helper::ImageUsageFlags::ColorAttachment | helper::ImageUsageFlags::Sampled, size));
			m_metallicOutputs.back()->createView();
			metallicInputs.push_back({ m_metallicOutputs.back(), VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL });
		}

		m_colorImages.push_back(albedoInputs);
		m_colorImages.push_back(normalInputs);
		m_colorImages.push_back(roughnessInputs);
		m_colorImages.push_back(metallicInputs);
	}
}
