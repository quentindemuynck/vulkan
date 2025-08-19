#pragma once

#include "Ipass.h"
#include "scene.h"
#include "vulkanContext.h"

namespace QVR
{
	class LightingPass : public IPass
	{
	public:
		LightingPass(VulkanContext& context, std::vector<helper::Image*> albedoInputs, 
			std::vector<helper::Image*> normalInputs, std::vector<helper::Image*> roughnessInputs, 
			std::vector<helper::Image*> metallicInputs, scene::Scene* scene, Camera* camera,
			helper::Image* depthInput, helper::Image* environment, helper::Image* irradiance
			, std::vector<helper::Image*> shadowMaps);
		LightingPass(const LightingPass&) = delete;
		LightingPass(LightingPass&&) = delete;
		LightingPass& operator=(const LightingPass&) = delete;
		LightingPass& operator=(LightingPass&&) = delete;
		virtual ~LightingPass();
		void draw(VkCommandBuffer commandBuffer, uint32_t imageIndex) override;
		virtual void swapChainRecreation() override;

		virtual void update(VkCommandBuffer commandBuffer, uint32_t imageIndex) override;

		std::vector<helper::Image*> getHdrLightingOutputs() const { return m_hdrLightingOutputs; } // Get the HDR lighting outputs
		virtual void freeImages() override;


	private:

		void writeDescriptors();
		void createPass() override;
		void createPipeline();
		void createDescriptors();
		void createImages();
		void createBuffers();
		void updateDescriptor(VkCommandBuffer commandBuffer, uint32_t frameIndex);

		VulkanContext& m_vulkanContext;
		helper::Sampler* m_sampler{ nullptr }; // Sampler for images
		helper::Sampler* m_envSampler{ nullptr }; // Sampler for images
		helper::Sampler* m_comparOpSampler{ nullptr };



		// INPUT
		std::vector<helper::Image*> m_albedoInputs; // Inputs for albedo
		std::vector<helper::Image*> m_normalInputs; // Inputs for normals
		std::vector<helper::Image*> m_roughnessInputs; // Inputs for roughness
		std::vector<helper::Image*> m_metallicInputs; // Inputs for metallic
		std::vector<descriptors::DescriptorSetLayout*> m_descriptorSetLayouts;
		scene::Scene* m_scene{ nullptr };
		Camera* m_camera{ nullptr };
		helper::Image* m_depthInput{ nullptr }; // Depth input for lighting pass, used for depth testing
		helper::Image* m_environment{ nullptr };
		helper::Image* m_irradianceMap{ nullptr };
		std::vector<helper::Image*> m_shadowMaps; // Inputs for metallic


		// OUTPUT
		std::vector<helper::Image*> m_hdrLightingOutputs{ nullptr }; // Output image for lighting pass
		std::vector<VkDescriptorSet> m_lightDescriptors; // Descriptor set for lighting pass
		std::vector<helper::Buffer*> m_invViewProjBuffer; // Outputs for lighting pass
		std::vector<helper::Buffer*> m_cameraPosition; // Outputs for lighting pass

	};
}