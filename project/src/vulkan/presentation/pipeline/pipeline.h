#pragma once
#include <string>
#include <vulkan/vulkan_core.h>

#include "descriptorSetLayout.h"
#include "swapChain.h"

#include "structs.h"
#include "texture.h"

namespace QVR
{
	struct PipelineSpecifications
	{
		std::vector<descriptors::DescriptorSetLayout*> descriptorSetLayouts = {};
		bool depthTest = true;
		bool depthWrite = true;

		std::vector<VkFormat> colorAttachmentFormats = {};
		std::vector<scene::ChannelPack> colorAttachmentChannelPacks = {}; 
		VkFormat depthFormat = VK_FORMAT_UNDEFINED;       
		VkFormat stencilFormat = VK_FORMAT_UNDEFINED;       
		uint32_t viewMask = 0;
		bool culling = true;
		bool vertexInputEnabled = true;
		bool depthBias = false;
		float depthBiasConstantFactor{ 1.25f };
		float depthBiasClamp{ 0.0f };
		float depthBiasSlope{ 1.75f };


		std::vector<VkPushConstantRange> pushConstantRanges{};
	};

	class Pipeline final
	{
	public:
		Pipeline(util::DeletionQueue& deletionQueue, VkDevice device, SwapChain& swapchain, const std::string& vertexShaderFile, const std::string& fragmentShaderFile, PipelineSpecifications specs = {}, std::string pipeLineName = "Default");
		Pipeline(const Pipeline&) = delete;
		Pipeline(Pipeline&&) = delete;
		Pipeline& operator=(const Pipeline&) = delete;
		Pipeline& operator=(Pipeline&&) = delete;
		virtual ~Pipeline() = default;
		VkPipeline getPipeline() const { return m_pipeline; }
		VkPipelineLayout getPipelineLayout() const { return m_pipelineLayout; }
	private:
		void createGraphicsPipeline(VkDevice device, const std::string& vertexShaderFile, const std::string& fragmentShaderFile, PipelineSpecifications specs);
		void destroyPipeline();
		util::DeletionQueue& m_deletionQueue; // Deletion queue for cleanup
		VkPipeline m_pipeline{ VK_NULL_HANDLE };
		VkPipelineLayout m_pipelineLayout{ VK_NULL_HANDLE };
		SwapChain& m_swapchain; // Reference to the swapchain
		VkDevice m_device{ VK_NULL_HANDLE }; // Vulkan device handle

		// Debug
		std::string m_pipeLineName;
	};
}
