#include "depthPrePass.h"
#include <unordered_set>

namespace QVR
{
	DepthPrePass::DepthPrePass(VulkanContext& context, scene::Scene* scene, Camera* camera)
		:m_vulkanContext(context), m_camera(camera), m_scene(scene)
	{
		m_renderExtend = m_vulkanContext.getSwapChain()->getSwapChainExtent();

		createPass();
	}

	DepthPrePass::~DepthPrePass()
	{

		delete m_depth;
		m_depth = nullptr;

		delete m_pipeline;
		m_pipeline = nullptr;
	}

	void DepthPrePass::draw(VkCommandBuffer commandBuffer, uint32_t imageIndex)
	{
		for (auto& model : m_scene->getModels()) 
		{
			if (!model) continue;
			model->updateMvpBuffers(imageIndex, m_camera);

			VkDescriptorSet mvpSet = model->getMvpSet(imageIndex);
			VkDescriptorSet materialSet = model->getMaterial()->getDescriptorSet();
			VkDescriptorSet sets[] = { mvpSet, materialSet };

			vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
				m_pipeline->getPipelineLayout(), 0, 2, sets, 0, nullptr);

			model->draw(commandBuffer, m_pipeline);
		}
	}

	void DepthPrePass::swapChainRecreation()
	{
		glm::vec2 size = { m_vulkanContext.getSwapChain()->getSwapChainExtent().width, m_vulkanContext.getSwapChain()->getSwapChainExtent().height };
		m_depth->recreate(size);
		m_renderExtend = m_vulkanContext.getSwapChain()->getSwapChainExtent();

	}

	void DepthPrePass::update(VkCommandBuffer commandBuffer, uint32_t imageIndex)
	{
		IPass::update(commandBuffer, imageIndex);
		m_depth->cmdTransition(commandBuffer, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);
	}

	void DepthPrePass::freeImages()
	{
		m_depth->destroyImageAndAllocNow();

	}

	void DepthPrePass::createPass()
	{
		createImages(); // Create depth image
		createDescriptors();
		createPipeline();
		std::cout << "Depth pre-pass created!" << std::endl;
	}

	void DepthPrePass::createPipeline()
	{
		PipelineSpecifications specs;
		specs.descriptorSetLayouts = m_descriptorSetLayouts;
		specs.depthTest = true;
		specs.depthWrite = true;
		specs.colorAttachmentFormats = {}; // no normal
		specs.depthFormat = m_depth->getFormat();
		specs.stencilFormat = VK_FORMAT_UNDEFINED;
		specs.vertexInputEnabled = true;

		m_pipeline = new Pipeline(
			m_vulkanContext.getDeletionQueue(),
			m_vulkanContext.getLogicalDeviceManager()->getLogicalDevice(),
			*m_vulkanContext.getSwapChain(),
			"../shaders/depthPrePass.vert.spv", "../shaders/depthPrePass.frag.spv",
			specs,
			"DepthPrePass"
		);
	}

	void DepthPrePass::createDescriptors()
	{
		auto& mvpLayout = descriptors::MVPSet::MVP(m_vulkanContext);
		m_descriptorSetLayouts.push_back(&mvpLayout);

		auto& material = descriptors::materialSet::Material(m_vulkanContext);
		m_descriptorSetLayouts.push_back(&material);

		std::unordered_set<scene::Material*> uniqueMaterials;
		for (auto* mdl : m_scene->getModels())
		{
			if (!mdl) continue;
			auto* mat = mdl->getMaterial();

			if (mat && uniqueMaterials.insert(mat).second)
			{
				mat->buildDescriptorSet(material);
			}
		}
	}

	void DepthPrePass::createImages()
	{
		glm::vec2 size = {
		m_vulkanContext.getSwapChain()->getSwapChainExtent().width,
		m_vulkanContext.getSwapChain()->getSwapChainExtent().height
		};

		m_depth = new helper::Image(
			&m_vulkanContext,
			helper::ImageType::Depth,
			helper::ImageUsageFlags::DepthStencilAttachment | helper::ImageUsageFlags::Sampled,
			size
		);
		m_depth->createView();
	}
}
