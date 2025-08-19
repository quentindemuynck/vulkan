#include "simpleShaderPass.h"

#include <chrono>
#include <unordered_set>

#include "descriptorSetLayout.h"
#include "descriptorSets.h"
#include "descriptorWriter.h"

namespace QVR
{
	SimpleShaderPass::SimpleShaderPass(VulkanContext& context, scene::Scene* scene, Camera* camera):
		m_vulkanContext(context), m_scene(scene), m_camera(camera)
	{
		m_renderExtend = m_vulkanContext.getSwapChain()->getSwapChainExtent();

		createPass();
		std::cout << "Simple shader pass created!" << std::endl;
	}

	SimpleShaderPass::~SimpleShaderPass()
	{

		if (m_pipeline != nullptr)
		{
			delete m_pipeline;
			m_pipeline = nullptr;
		}
	}

	void SimpleShaderPass::draw(VkCommandBuffer commandBuffer, uint32_t imageIndex)
	{
		for (auto& model : m_scene->getModels())
		{
			if (model)
			{
				model->updateMvpBuffers(imageIndex, m_camera); // Update MVP buffers for the model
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

	void SimpleShaderPass::swapChainRecreation()
	{
		IPass::swapChainRecreation();
		glm::vec2 size = { m_vulkanContext.getSwapChain()->getSwapChainExtent().width, m_vulkanContext.getSwapChain()->getSwapChainExtent().height };

		m_depth->recreate(size);
	}

	void SimpleShaderPass::createPass()
	{
		useSwapchain();

		createImages(); // Create depth image
		createDescriptors();
		createPipeline();
	}

	void SimpleShaderPass::createPipeline()
	{
		PipelineSpecifications specs;
		specs.descriptorSetLayouts = m_descriptorSetLayouts;
		specs.depthTest = true;
		specs.depthWrite = true;
		specs.colorAttachmentFormats = { m_vulkanContext.getSwapChain()->getSwapChainImageFormat() };
		specs.depthFormat = m_depth->getFormat();
		specs.stencilFormat = VK_FORMAT_UNDEFINED;

		m_pipeline = new Pipeline(m_vulkanContext.getDeletionQueue(),
			m_vulkanContext.getLogicalDeviceManager()->getLogicalDevice(),
			*m_vulkanContext.getSwapChain(),
			"../shaders/shader.vert.spv", "../shaders/shader.frag.spv",specs ,"SimpleShaderPass");

	}

	void SimpleShaderPass::createDescriptors()
	{
		//MVP
		auto& mvpLayout = descriptors::MVPSet::MVP(m_vulkanContext);

		m_descriptorSetLayouts.push_back(&mvpLayout);

		const auto& models = m_scene->getModels();

		// Material

		auto& materialLayout = descriptors::materialSet::Material(m_vulkanContext);

		m_descriptorSetLayouts.push_back(&materialLayout);

		std::unordered_set<scene::Material*> uniqueMaterials;
		for (auto* mdl : m_scene->getModels())
		{
			if (!mdl) continue;
			auto* mat = mdl->getMaterial();

			if (mat && uniqueMaterials.insert(mat).second)
			{
				mat->buildDescriptorSet(*m_descriptorSetLayouts[1]);
			}
		}

	}

	void SimpleShaderPass::createImages()
	{
		glm::vec2 size = { m_vulkanContext.getSwapChain()->getSwapChainExtent().width, m_vulkanContext.getSwapChain()->getSwapChainExtent().height };

		m_depth = new helper::Image(&m_vulkanContext, helper::ImageType::Depth, helper::ImageUsageFlags::DepthStencilAttachment, size);
		m_depth->createView();
	}
}
