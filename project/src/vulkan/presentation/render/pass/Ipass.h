#pragma once
#include "image.h"
#include "pipeline.h"
#include "renderPass.h"


namespace QVR
{
	struct ImageInput {
		helper::Image* image;
		VkImageLayout neededLayout;
		VkAttachmentLoadOp loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		VkAttachmentStoreOp storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	};
	enum class DepthAccess { None, Write, ReadOnly };

	struct RenderTargetPlan
	{
		helper::Image* image = nullptr;            // output image
		uint32_t       layers = 1;                 
		VkExtent2D     extent{ 0,0 };                
		VkImageLayout  writeLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
		VkImageLayout  finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		VkClearValue   clearValue{ {{0.f,0.f,0.f,1.f}} };
		VkAttachmentLoadOp loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	};


	class IPass
	{
	public:

		IPass() = default;
		IPass(const IPass&) = delete;
		IPass(IPass&&) = delete;
		IPass& operator=(const IPass&) = delete;
		IPass& operator=(IPass&&) = delete;
		virtual ~IPass() = default;

		virtual void draw(VkCommandBuffer commandBuffer, uint32_t imageIndex) = 0;
		Pipeline* getPipeline() const { return m_pipeline; }
		helper::Image* getDepthImage() const { return m_depth; }

		std::vector<std::vector<ImageInput>> getColorImages() const { return m_colorImages; }
		virtual DepthAccess getDepthAccess() const { return DepthAccess::Write; }
		virtual void swapChainRecreation()
		{
			
		};

		void useSwapchain()
		{
			m_swapchainUsed = true;
		};

		bool isSwapchainUsed() const { return m_swapchainUsed; }

		virtual void update(VkCommandBuffer commandBuffer, uint32_t imageIndex) {}

		virtual void freeImages(){};

		virtual bool hasOffscreenPlan() const { return false; }
		virtual RenderTargetPlan offscreenTarget() const { return {}; }
		virtual void record(VkCommandBuffer command, uint32_t layerIndex) {}

		VkExtent2D getRenderExtent() { return m_renderExtend; }

	protected:
		Pipeline* m_pipeline{ nullptr };
		helper::Image* m_depth{ nullptr };
		std::vector<std::vector<ImageInput>> m_colorImages; // per frame
		VkExtent2D m_renderExtend{ 800, 600 };

	private:
		bool m_swapchainUsed{ false }; // Flag to check if the swapchain is used
		virtual void createPass() = 0;
	};
}
