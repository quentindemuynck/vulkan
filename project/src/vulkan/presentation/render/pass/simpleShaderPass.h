#pragma once
// Didn't know a proper name for this pass, so I just called it simpleShaderPass
// It is the pass used in the triangle example
#include "Ipass.h"
#include "pipeline.h"
#include "vulkanContext.h"
#include "renderPass.h"
#include "scene.h"

namespace QVR
{
	class SimpleShaderPass : public IPass
	{
	public:
		SimpleShaderPass(VulkanContext& context, scene::Scene* scene);
		SimpleShaderPass(const SimpleShaderPass&) = delete;
		SimpleShaderPass(SimpleShaderPass&&) = delete;
		SimpleShaderPass& operator=(const SimpleShaderPass&) = delete;
		SimpleShaderPass& operator=(SimpleShaderPass&&) = delete;
		virtual ~SimpleShaderPass();
		void draw(VkCommandBuffer commandBuffer, uint32_t imageIndex) override;

	private:
		void createPass() override;
		void createPipeline();

		VulkanContext& m_vulkanContext;
		scene::Scene* m_scene{ nullptr }; // Scene to render
	};
}
