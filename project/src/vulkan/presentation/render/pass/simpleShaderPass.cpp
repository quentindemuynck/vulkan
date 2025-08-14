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
		createPass();
		std::cout << "Simple shader pass created!" << std::endl;
	}

	SimpleShaderPass::~SimpleShaderPass()
	{
		for (auto& buffer : m_MvpBuffers)
		{
			for (auto& b : buffer)
			{
				if (b != nullptr)
				{
					delete b;
					b = nullptr;
				}
			}
		}

		if (m_renderPass != nullptr)
		{
			delete m_renderPass;
			m_renderPass = nullptr;
		}

		if (m_pipeline != nullptr)
		{
			delete m_pipeline;
			m_pipeline = nullptr;
		}
	}

	void SimpleShaderPass::draw(VkCommandBuffer commandBuffer, uint32_t imageIndex)
	{
		updateUnirformBuffers(imageIndex);

		int count{};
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
			count++;
		}
	}

	void SimpleShaderPass::swapChainRecreation()
	{
		IPass::swapChainRecreation();
		m_depth->destroy();
		createImages();
	}

	void SimpleShaderPass::createPass()
	{
		createUniformBuffers(); // Create uniform buffers for MVP matrices
		updateUnirformBuffers(0);
		updateUnirformBuffers(1);
		createImages(); // Create depth image
		createDescriptors();
		createPipeline();
	}

	void SimpleShaderPass::createPipeline()
	{
		m_renderPass = new RenderPass(m_vulkanContext.getDeletionQueue(),
			m_vulkanContext.getLogicalDeviceManager()->getLogicalDevice(),
			m_vulkanContext.getSwapChain()->getSwapChainImageFormat(), VK_FORMAT_D32_SFLOAT);

		PipelineSpecifications specs;
		specs.descriptorSetLayouts = m_descriptorSetLayouts;

		m_pipeline = new Pipeline(m_vulkanContext.getDeletionQueue(),
			m_vulkanContext.getLogicalDeviceManager()->getLogicalDevice(),
			*m_vulkanContext.getSwapChain(), m_renderPass->get(),
			"../shaders/shader.vert.spv", "../shaders/shader.frag.spv",specs ,"SimpleShaderPass");

	}

	void SimpleShaderPass::createDescriptors()
	{
		//MVP
		auto& mvpLayout = descriptors::MVPSet::MVP(m_vulkanContext);

		m_descriptorSetLayouts.push_back(&mvpLayout);

		const auto& models = m_scene->getModels();
		for (size_t i = 0; i < models.size(); ++i)
		{
			if (!models[i]) continue;
			models[i]->buildMvpDescriptorSets(*m_descriptorSetLayouts[0], m_MvpBuffers[i]);
		}

		// Material

		auto& materialLayout = descriptors::materialSet::Material(m_vulkanContext);

		m_descriptorSetLayouts.push_back(&materialLayout);

		std::unordered_set<scene::Material*> uniqueMaterials;
		for (auto* mdl : models)
		{
			if (!mdl) continue;
			auto * mat = mdl->getMaterial();

			if (mat && uniqueMaterials.insert(mat).second)
			{
				mat->buildDescriptorSet(*m_descriptorSetLayouts[1]);
			}
		}

	}

	void SimpleShaderPass::createUniformBuffers()
	{
		const auto& models = m_scene->getModels();
		m_MvpBuffers.clear();
		m_MvpBuffers.reserve(models.size());

		for (const auto& model : models)
		{
			m_MvpBuffers.emplace_back();
			auto& perFrame = m_MvpBuffers.back();

			if (model)
			{
				perFrame.reserve(m_vulkanContext.MAX_FRAMES_IN_FLIGHT);

				for (uint32_t i = 0; i < m_vulkanContext.MAX_FRAMES_IN_FLIGHT; ++i)
				{
					perFrame.push_back(new helper::Buffer(
						sizeof(util::MVP),
						VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
						VMA_MEMORY_USAGE_CPU_TO_GPU,
						m_vulkanContext.getDeviceAllocator()
					));

					m_vulkanContext.getDeletionQueue().push([buffer = perFrame.back()]() {
						buffer->destroy();
						});
				}
			}
			else
			{
				std::cerr << "Warning: Encountered a null model in the scene while creating uniform buffers."
					<< std::endl;
			}
		}
	}

	void SimpleShaderPass::createImages()
	{
		glm::vec2 size = { m_vulkanContext.getSwapChain()->getSwapChainExtent().width, m_vulkanContext.getSwapChain()->getSwapChainExtent().height };
		m_depth = new helper::Image(&m_vulkanContext, helper::ImageType::Depth, helper::ImageUsageFlags::DepthStencilAttachment, size);
		m_depth->createView();
	}

	void SimpleShaderPass::updateUnirformBuffers(uint32_t currentImage)
	{
		const auto& models = m_scene->getModels();
		for (size_t i = 0; i < models.size(); ++i)
		{
			if (models[i])
			{
				util::MVP mvp{};
				mvp.model = models[i]->getModelMatrix();
				mvp.view = m_camera->getViewMatrix();
				mvp.projection =m_camera->getProjectionMatrix();
				auto& buffer = m_MvpBuffers[i][currentImage];
				buffer->upload(&mvp, sizeof(util::MVP));
			}
			else
			{
				std::cerr << "Warning: Encountered a null model in the scene while updating uniform buffers."
					<< std::endl;
			}
		}
	}
}
