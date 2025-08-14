#pragma once
#include "image.h"
#include "pipeline.h"
#include "renderPass.h"


namespace QVR
{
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

		RenderPass* getRenderPass() const { return m_renderPass; }
		Pipeline* getPipeline() const { return m_pipeline; }
		helper::Image* getDepthImage() const { return m_depth; }
		virtual void swapChainRecreation()
		{
			
		};

	protected:
		RenderPass* m_renderPass{ nullptr };
		Pipeline* m_pipeline{ nullptr };
		helper::Image* m_depth{ nullptr };

	private:
		virtual void createPass() = 0;
	};
}
