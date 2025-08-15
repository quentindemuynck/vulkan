#include "depthPrePass.h"

namespace QVR
{
	DepthPrePass::DepthPrePass(VulkanContext& context, scene::Scene* scene, Camera* camera)
		:m_vulkanContext(context)
	{
	}

	DepthPrePass::~DepthPrePass()
	{
	}

	void DepthPrePass::draw(VkCommandBuffer commandBuffer, uint32_t imageIndex)
	{
	}

	void DepthPrePass::swapChainRecreation()
	{
		IPass::swapChainRecreation();
	}

	void DepthPrePass::createPass()
	{
	}

	void DepthPrePass::createPipeline()
	{
	}

	void DepthPrePass::createDescriptors()
	{
	}

	void DepthPrePass::createImages()
	{
	}
}
