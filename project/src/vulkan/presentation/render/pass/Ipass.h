#pragma once
#include "image.h"
#include "pipeline.h"
#include "renderPass.h"


namespace QVR
{
	struct ImageInput { helper::Image* image; VkImageLayout neededLayout; };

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
		virtual void swapChainRecreation()
		{
			
		};

		void useSwapchain()
		{
			m_swapchainUsed = true;
		};

		bool isSwapchainUsed() const { return m_swapchainUsed; }

	protected:
		Pipeline* m_pipeline{ nullptr };
		helper::Image* m_depth{ nullptr };
		std::vector<std::vector<ImageInput>> m_colorImages; // per frame

	private:
		bool m_swapchainUsed{ false }; // Flag to check if the swapchain is used
		virtual void createPass() = 0;
	};
}
