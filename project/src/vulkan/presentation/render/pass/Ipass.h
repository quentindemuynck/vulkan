#pragma once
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

	protected:
		RenderPass* m_renderPass{ nullptr };
		Pipeline* m_pipeline{ nullptr };

	private:
		virtual void createPass() = 0;
	};
}
