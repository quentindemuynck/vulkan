#include "equirectToCubePass.h"

namespace QVR
{
	EquirectToCubePass::EquirectToCubePass(VulkanContext& context, helper::Image* equirectInput, uint32_t faceSize,
		VkFormat cubeFormat)
			:m_vulkanContext(context) , m_equirectInput(equirectInput), m_faceSize(faceSize), m_cubeFormat(cubeFormat)
	{
	}

	EquirectToCubePass::~EquirectToCubePass()
	{
	}

	void EquirectToCubePass::draw(VkCommandBuffer commandBuffer, uint32_t imageIndex)
	{
	}

	void EquirectToCubePass::freeImages()
	{
		IPass::freeImages();
	}

	void EquirectToCubePass::createPass()
	{
	}

	void EquirectToCubePass::createImages()
	{
	}

	void EquirectToCubePass::createDescriptors()
	{
	}

	void EquirectToCubePass::writeDescriptors()
	{
	}

	void EquirectToCubePass::createPipeline()
	{
	}
}
