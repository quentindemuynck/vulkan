#include "shadowMapping.h"
#include "light.h"
#include "descriptorWriter.h"
#include "descriptorSets.h"
#include "descriptorSetLayout.h"

namespace QVR
{
	ShadowMapping::ShadowMapping(VulkanContext& context, scene::Scene* scene, uint32_t resolution)
		:m_vulkanContext(context), m_scene(scene), m_resolution(resolution)
	{
		createPass();
		m_renderExtend.width = m_resolution;
		m_renderExtend.height = m_resolution;

		std::cout << "SHADOWPASS CRETED" << std::endl;
	}

	ShadowMapping::~ShadowMapping()
	{
		delete m_pipeline;
		m_pipeline = nullptr;

		for (auto& shadowmap : m_shadowMap)
		{
			delete shadowmap;
		}

		for (auto& row : m_lightVPBuffer) {
			for (auto& buf : row) {
				delete buf;
			}
			row.clear();
		}
		m_lightVPBuffer.clear();

		for (auto& row : m_lightViewBuffer) {
			for (auto& buf : row) {
				delete buf;
			}
			row.clear();
		}
		m_lightViewBuffer.clear();

		for (auto& row : m_lightProjBuffer) {
			for (auto& buf : row) {
				delete buf;
			}
			row.clear();
		}
		m_lightProjBuffer.clear();

	}

	void ShadowMapping::draw(VkCommandBuffer commandBuffer, uint32_t frameIndex)
	{
		for (VkDescriptorSet lightSet : m_shadowDescriptors.at(frameIndex))  
		{
			for (auto& model : m_scene->getModels())
			{
				VkDescriptorSet mvpSet = model->getMvpSet(frameIndex);

				VkDescriptorSet sets[] = { lightSet, mvpSet }; 
				vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
					m_pipeline->getPipelineLayout(),
					 0,  2, sets,
					0, nullptr);

				model->draw(commandBuffer, m_pipeline);
			}
		}
	}



	void ShadowMapping::update(VkCommandBuffer commandBuffer, uint32_t frameIndex)
	{
		IPass::update(commandBuffer, frameIndex);
		updateDescriptor(commandBuffer, frameIndex);
		m_depth = m_shadowMap.at(frameIndex);
		m_shadowMap.at(frameIndex)->cmdTransition(commandBuffer, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);
	}

	void ShadowMapping::swapChainRecreation()
	{
		IPass::swapChainRecreation();
	}

	void ShadowMapping::freeImages()
	{
		IPass::freeImages();
		for (auto& shadowmap : m_shadowMap)
		{
			shadowmap->destroyImageAndAllocNow();
		}
	}

	void ShadowMapping::createPass()
	{
		createImages();
		createBuffers();
		createDescriptors();
		createPipeline();
	}

	void ShadowMapping::createPipeline()
	{
		PipelineSpecifications specs;
		specs.descriptorSetLayouts = m_descriptorSetLayouts;
		specs.depthTest = true;
		specs.depthWrite = true; 
		specs.colorAttachmentFormats = {  };
		specs.depthFormat = m_shadowMap.at(0)->getFormat();

		specs.stencilFormat = VK_FORMAT_UNDEFINED;
		specs.culling = true;
		specs.vertexInputEnabled = true;
		specs.depthBias = true;


		m_pipeline = new Pipeline(
			m_vulkanContext.getDeletionQueue(),
			m_vulkanContext.getLogicalDeviceManager()->getLogicalDevice(),
			*m_vulkanContext.getSwapChain(),
			"../shaders/shadow.vert.spv", "../shaders/depthPrePass.frag.spv",
			specs,
			"ShadowMapping");
	}

	void ShadowMapping::createDescriptors()
	{
		m_descriptorSetLayouts.clear();
		auto& layout = descriptors::shadowMapping::shadowMapping(m_vulkanContext);
		m_descriptorSetLayouts.push_back(&layout);

		auto& mvpLayout = descriptors::MVPSet::MVP(m_vulkanContext);
		m_descriptorSetLayouts.push_back(&mvpLayout);

		m_shadowDescriptors.clear();
		m_shadowDescriptors.resize(m_vulkanContext.MAX_FRAMES_IN_FLIGHT);

		const size_t numLights = m_scene->getDirectionalLights().size();

		for (uint32_t i = 0; i < m_vulkanContext.MAX_FRAMES_IN_FLIGHT; ++i)
		{
			m_shadowDescriptors[i].clear();
			m_shadowDescriptors[i].reserve(numLights);

			for (size_t l = 0; l < numLights; ++l)
			{
				VkDescriptorSet ds = m_vulkanContext.getDescriptorAllocator()->allocateDescriptorSet(layout);
				m_shadowDescriptors[i].push_back(ds);
			}
		}


		writeDescriptors();
	}

	void ShadowMapping::createImages()
	{

		m_shadowMap.clear();
		m_shadowMap.reserve(m_vulkanContext.MAX_FRAMES_IN_FLIGHT);

		for (int i = 0; i < m_vulkanContext.MAX_FRAMES_IN_FLIGHT; ++i)
		{
			m_shadowMap.push_back(new helper::Image(&m_vulkanContext, helper::ImageType::Depth, helper::ImageUsageFlags::DepthStencilAttachment | helper::ImageUsageFlags::Sampled, glm::vec2{ m_resolution, m_resolution }));
			m_shadowMap.back()->createView();
		}
	}

	void ShadowMapping::createBuffers()
	{
		const VkDeviceSize bufferSize = sizeof(glm::mat4);
		const uint32_t frames = m_vulkanContext.MAX_FRAMES_IN_FLIGHT;
		const size_t numLights = m_scene->getDirectionalLights().size();


		m_lightProjBuffer.assign(frames, {});
		m_lightViewBuffer.assign(frames, {});
		m_lightVPBuffer.assign(frames, {});

		for (uint32_t i = 0; i < frames; ++i)
		{
			m_lightProjBuffer[i].reserve(numLights);
			m_lightViewBuffer[i].reserve(numLights);
			m_lightVPBuffer[i].reserve(numLights);

			for (size_t l = 0; l < numLights; ++l)
			{
				m_lightProjBuffer[i].push_back(new helper::Buffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, VMA_MEMORY_USAGE_AUTO, m_vulkanContext.getDeviceAllocator()));
				m_lightViewBuffer[i].push_back(new helper::Buffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, VMA_MEMORY_USAGE_AUTO, m_vulkanContext.getDeviceAllocator()));
				m_lightVPBuffer[i].push_back(new helper::Buffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, VMA_MEMORY_USAGE_AUTO, m_vulkanContext.getDeviceAllocator()));
			}

			m_vulkanContext.getDeletionQueue().push([this, i]() {
				for (auto* buffer : m_lightProjBuffer[i]) { buffer->destroy();  }
				for (auto* buffer : m_lightViewBuffer[i]) { buffer->destroy();  }
				for (auto* buffer : m_lightVPBuffer[i]) { buffer->destroy();  }
				});
		}
	}


	void ShadowMapping::writeDescriptors()
	{
		auto& description = descriptors::shadowMapping::shadowMapping(m_vulkanContext);

		for (uint32_t i = 0; i < m_vulkanContext.MAX_FRAMES_IN_FLIGHT; ++i)
		{
			for (size_t j = 0; j < m_shadowDescriptors[i].size(); ++j)
			{
				descriptors::DescriptorWriter writer{ description, m_vulkanContext.getLogicalDeviceManager(), m_vulkanContext.getPhysicalDeviceManager()->getVulkanLimits() };
				writer.writeBuffer(descriptors::shadowMapping::lightViewProjection, *m_lightVPBuffer[i][j], 0, sizeof(glm::mat4), VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER);
				writer.writeBuffer(descriptors::shadowMapping::lightView, *m_lightViewBuffer[i][j], 0, sizeof(glm::mat4), VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER);
				writer.writeBuffer(descriptors::shadowMapping::lightProjection, *m_lightProjBuffer[i][j], 0, sizeof(glm::mat4), VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER);
				writer.update(m_shadowDescriptors[i][j], description.getDescription());
			}
		}
	}


	void ShadowMapping::updateDescriptor(VkCommandBuffer commandBuffer, uint32_t frameIndex)
	{
		for (size_t i = 0; i < m_shadowDescriptors[frameIndex].size(); ++i)
		{
			auto* VProjBuffer = m_lightVPBuffer[frameIndex][i];
			auto* viewBuffer = m_lightViewBuffer[frameIndex][i];
			auto* projBuffer = m_lightProjBuffer[frameIndex][i];

			auto& light = m_scene->getDirectionalLights().at(i);
			scene::LightMatrices matrices = scene::computeDirectionalLightMatrices(m_scene->getAABB(), light.direction, 0.01, m_resolution);
			light.lightVP = matrices.viewProj;
			m_scene->updateGpuBuffers_NoResize(&m_vulkanContext);

			auto* staging = new helper::Buffer(sizeof(glm::mat4), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_MEMORY_USAGE_CPU_ONLY, m_vulkanContext.getDeviceAllocator());

			staging->upload(&matrices.viewProj, sizeof(glm::mat4));
			VProjBuffer->copyData(staging, sizeof(glm::mat4), *m_vulkanContext.getCommandPool(), *m_vulkanContext.getLogicalDeviceManager());
			staging->destroy(); delete staging; staging = nullptr;

			staging = new helper::Buffer(sizeof(glm::mat4), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_MEMORY_USAGE_CPU_ONLY, m_vulkanContext.getDeviceAllocator());
			staging->upload(&matrices.proj, sizeof(glm::mat4));
			projBuffer->copyData(staging, sizeof(glm::mat4), *m_vulkanContext.getCommandPool(), *m_vulkanContext.getLogicalDeviceManager());
			staging->destroy(); delete staging; staging = nullptr;

			staging = new helper::Buffer(sizeof(glm::mat4), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_MEMORY_USAGE_CPU_ONLY, m_vulkanContext.getDeviceAllocator());
			staging->upload(&matrices.view, sizeof(glm::mat4));
			viewBuffer->copyData(staging, sizeof(glm::mat4), *m_vulkanContext.getCommandPool(), *m_vulkanContext.getLogicalDeviceManager());
			staging->destroy(); delete staging; staging = nullptr;
		}
	}

}
