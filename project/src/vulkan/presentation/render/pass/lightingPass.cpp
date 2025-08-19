#include "lightingPass.h"

namespace QVR
{
	LightingPass::LightingPass(VulkanContext& context, std::vector<helper::Image*> albedoInputs,
		std::vector<helper::Image*> normalInputs, std::vector<helper::Image*> roughnessInputs,
		std::vector<helper::Image*> metallicInputs, scene::Scene* scene, Camera* camera,
		helper::Image* depthInput, helper::Image* environment, helper::Image* irradiance, std::vector<helper::Image*> shadowMaps)
		:m_vulkanContext(context), m_albedoInputs(albedoInputs), m_normalInputs(normalInputs),
		m_roughnessInputs(roughnessInputs), m_metallicInputs(metallicInputs),
		m_scene(scene), m_camera(camera), m_depthInput(depthInput)
		, m_environment(environment), m_irradianceMap(irradiance), m_shadowMaps(shadowMaps)
	{
		m_renderExtend = m_vulkanContext.getSwapChain()->getSwapChainExtent();

		createPass();
	}

	LightingPass::~LightingPass()
	{
		delete m_sampler;
		m_sampler = nullptr;
		delete m_envSampler;
		m_envSampler = nullptr;
		delete m_comparOpSampler;
		m_comparOpSampler = nullptr;

		for (auto img : m_hdrLightingOutputs)
		{
			delete img;
		}

		delete m_pipeline;
		m_pipeline = nullptr;
	}

	void LightingPass::draw(VkCommandBuffer commandBuffer, uint32_t imageIndex)
	{
		VkDescriptorSet set = m_lightDescriptors.at(imageIndex);
		vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
			m_pipeline->getPipelineLayout(), 0, 1, &set, 0, nullptr);

		vkCmdDraw(commandBuffer,3,1,0,0);
	}

	void LightingPass::swapChainRecreation()
	{
		glm::vec2 size = { m_vulkanContext.getSwapChain()->getSwapChainExtent().width, m_vulkanContext.getSwapChain()->getSwapChainExtent().height };

		for (auto& image : m_hdrLightingOutputs) {
			image->recreate(size);
		}

		writeDescriptors();
		m_renderExtend = m_vulkanContext.getSwapChain()->getSwapChainExtent();

	}

	void LightingPass::update(VkCommandBuffer commandBuffer, uint32_t imageIndex)
	{
		IPass::update(commandBuffer, imageIndex);
		updateDescriptor(commandBuffer, imageIndex);
		m_depthInput->cmdTransition(commandBuffer, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

		m_hdrLightingOutputs.at(imageIndex)->cmdTransition(commandBuffer, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
		m_shadowMaps.at(imageIndex)->cmdTransition(commandBuffer, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

	}

	void LightingPass::freeImages()
	{
		for (auto img : m_hdrLightingOutputs)
		{
			img->destroyImageAndAllocNow();
		}
	}

	void LightingPass::writeDescriptors()
	{
		auto& lightLayout = descriptors::lightSet::Light(m_vulkanContext);

		for (int i = 0; i < m_vulkanContext.MAX_FRAMES_IN_FLIGHT; ++i)
		{
			auto& albedoImage = m_albedoInputs[i];
			auto& normalImage = m_normalInputs[i];
			auto& roughnessImage = m_roughnessInputs[i];
			auto& metallicImage = m_metallicInputs[i];

			descriptors::DescriptorWriter writer{ lightLayout, m_vulkanContext.getLogicalDeviceManager(), m_vulkanContext.getPhysicalDeviceManager()->getVulkanLimits() };
			writer.writeBuffer(descriptors::lightSet::invViewProjection, *m_invViewProjBuffer.at(i), 0, sizeof(glm::mat4));
			writer.writeBuffer(descriptors::lightSet::cameraPosition, *m_cameraPosition.at(i), 0, sizeof(glm::vec3));

			writer.writeImage(descriptors::lightSet::albedoInput, *m_albedoInputs[i], m_sampler->getSampler(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
			writer.writeImage(descriptors::lightSet::normalInput, *m_normalInputs[i], m_sampler->getSampler(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
			writer.writeImage(descriptors::lightSet::roughnessInput, *m_roughnessInputs[i], m_sampler->getSampler(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
			writer.writeImage(descriptors::lightSet::metallicInput, *m_metallicInputs[i], m_sampler->getSampler(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
			writer.writeImage(descriptors::lightSet::depthInput, *m_depthInput, m_sampler->getSampler(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
			writer.writeBuffer(descriptors::lightSet::lightCount, *m_scene->getlightCountBuffer(), 0, m_scene->getlightCountBuffer()->getSize());
			writer.writeBuffer(descriptors::lightSet::directionalLights, *m_scene->getDirectionalLightBuffer(), 0, m_scene->getDirectionalLightBuffer()->getSize(), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
			writer.writeBuffer(descriptors::lightSet::pointLights, *m_scene->getPointLightsBuffer(), 0, m_scene->getPointLightsBuffer()->getSize(), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
			writer.writeImage(descriptors::lightSet::environmentMap, *m_environment, m_envSampler->getSampler(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
			writer.writeImage(descriptors::lightSet::irradianceMap, *m_irradianceMap, m_envSampler->getSampler(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
			writer.writeImage(descriptors::lightSet::shadowMap, *m_shadowMaps.at(i), m_comparOpSampler->getSampler(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);


			writer.update(m_lightDescriptors[i], lightLayout.getDescription());
		}
		
	}

	void LightingPass::createPass()
	{
		createImages();
		createBuffers();
		createDescriptors();
		createPipeline();
		std::cout << "lighting pass created!" << std::endl;
	}

	void LightingPass::createPipeline()
	{
		PipelineSpecifications specs;
		specs.descriptorSetLayouts = m_descriptorSetLayouts;
		specs.depthTest = false;
		specs.depthWrite = false; // prepass does this it uses the depth tho
		specs.colorAttachmentFormats = { m_hdrLightingOutputs.at(0)->getFormat() };

		specs.stencilFormat = VK_FORMAT_UNDEFINED;
		specs.culling = false;
		specs.vertexInputEnabled = false;


		m_pipeline = new Pipeline(
			m_vulkanContext.getDeletionQueue(),
			m_vulkanContext.getLogicalDeviceManager()->getLogicalDevice(),
			*m_vulkanContext.getSwapChain(),
			"../shaders/fullscreen.vert.spv", "../shaders/lightingPass.frag.spv",
			specs,
			"LightingPass");
	}

	void LightingPass::createDescriptors()
	{
		m_descriptorSetLayouts.clear();
		auto& lightLayout = descriptors::lightSet::Light(m_vulkanContext);
		m_descriptorSetLayouts.push_back(&lightLayout);

		for (int i = 0; i < m_vulkanContext.MAX_FRAMES_IN_FLIGHT; ++i)
		{
			VkDescriptorSet descriptorSet = m_vulkanContext.getDescriptorAllocator()->allocateDescriptorSet(lightLayout);
			descriptors::SetlayoutDescription lightLayoutDesc;

			m_lightDescriptors.push_back(descriptorSet);
		};

			
		writeDescriptors();


	}

	void LightingPass::createImages()
	{

		m_sampler = new helper::Sampler(&m_vulkanContext);
		m_envSampler = new helper::Sampler(&m_vulkanContext, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE);
		m_comparOpSampler = new helper::Sampler(&m_vulkanContext, VK_SAMPLER_ADDRESS_MODE_REPEAT, VK_TRUE);

		std::vector<ImageInput> hdrLightingInputs;
		m_colorImages.clear();
		m_hdrLightingOutputs.clear();

		for (int i = 0; i < m_vulkanContext.MAX_FRAMES_IN_FLIGHT; ++i)
		{
			glm::vec2 size = { m_vulkanContext.getSwapChain()->getSwapChainExtent().width, m_vulkanContext.getSwapChain()->getSwapChainExtent().height };
			m_hdrLightingOutputs.push_back(new helper::Image(&m_vulkanContext, helper::ImageType::Color, helper::ImageUsageFlags::ColorAttachment | helper::ImageUsageFlags::Sampled, size, true)) ;
			m_hdrLightingOutputs.back()->createView();
			hdrLightingInputs.push_back({ m_hdrLightingOutputs.back(), VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL });
		}

		m_colorImages.push_back(hdrLightingInputs);
	}

	void LightingPass::createBuffers()
	{
		for (int i = 0; i < m_vulkanContext.MAX_FRAMES_IN_FLIGHT; ++i)
		{
			m_invViewProjBuffer.push_back(new helper::Buffer(sizeof(glm::mat4), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, VMA_MEMORY_USAGE_AUTO, m_vulkanContext.getDeviceAllocator()));
			auto& invViewProjBuffer = m_invViewProjBuffer.back();


			m_cameraPosition.push_back(new helper::Buffer(sizeof(glm::vec3), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, VMA_MEMORY_USAGE_AUTO, m_vulkanContext.getDeviceAllocator()));
			auto& cameraPositionBuffer = m_cameraPosition.back();
		}

		m_vulkanContext.getDeletionQueue().push([this]() {
			for (auto& buffer : m_invViewProjBuffer)
			{
				buffer->destroy();
				delete buffer;
			}
			m_invViewProjBuffer.clear();
			for (auto& buffer : m_cameraPosition)
			{
				buffer->destroy();
				delete buffer;

			}
			m_cameraPosition.clear();
			});
	}

	void LightingPass::updateDescriptor(VkCommandBuffer commandBuffer, uint32_t frameIndex)
	{
		if (frameIndex >= m_invViewProjBuffer.size() || frameIndex >= m_cameraPosition.size())
		{
			throw std::out_of_range("Frame index out of range for lighting pass descriptor update.");
		}

		auto& invViewProjBuffer = m_invViewProjBuffer[frameIndex];
		auto& cameraPositionBuffer = m_cameraPosition[frameIndex];

		glm::mat4 invViewProj = m_camera->getInverseViewProjection();



		auto stagingBuffferInvView = new helper::Buffer(sizeof(glm::mat4), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_MEMORY_USAGE_CPU_ONLY, m_vulkanContext.getDeviceAllocator());

		stagingBuffferInvView->upload(&invViewProj, sizeof(glm::mat4));

		invViewProjBuffer->copyData(stagingBuffferInvView, sizeof(glm::mat4), *m_vulkanContext.getCommandPool(), *m_vulkanContext.getLogicalDeviceManager());

		stagingBuffferInvView->destroy(); // Clean up the staging buffer after copying

		delete stagingBuffferInvView; // Clean up the staging buffer after copying
		stagingBuffferInvView = nullptr;


		auto stagingBuffferCameraPos = new helper::Buffer(sizeof(glm::vec3), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_MEMORY_USAGE_CPU_ONLY, m_vulkanContext.getDeviceAllocator());
		glm::vec3 cameraPos = m_camera->getPosition();
		stagingBuffferCameraPos->upload(&cameraPos, sizeof(glm::vec3));
		cameraPositionBuffer->copyData(stagingBuffferCameraPos, sizeof(glm::vec3), *m_vulkanContext.getCommandPool(), *m_vulkanContext.getLogicalDeviceManager());

		stagingBuffferCameraPos->destroy(); // Clean up the staging buffer after copying

		delete stagingBuffferCameraPos; // Clean up the staging buffer after copying
		stagingBuffferCameraPos = nullptr;

		auto& albedoImage = m_albedoInputs[frameIndex];
		auto& normalImage = m_normalInputs[frameIndex];
		auto& roughnessImage = m_roughnessInputs[frameIndex];
		auto& metallicImage = m_metallicInputs[frameIndex];

		albedoImage->cmdTransition(commandBuffer, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
		normalImage->cmdTransition(commandBuffer, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
		roughnessImage->cmdTransition(commandBuffer, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
		metallicImage->cmdTransition(commandBuffer, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
	}
}
