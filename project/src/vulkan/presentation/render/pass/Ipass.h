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

	protected:
		Pipeline* m_pipeline{ nullptr };
		helper::Image* m_depth{ nullptr };
		std::vector<std::vector<ImageInput>> m_colorImages; // per frame

	private:
		bool m_swapchainUsed{ false }; // Flag to check if the swapchain is used
		virtual void createPass() = 0;
	};
}
