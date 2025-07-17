#include "renderer.h"

namespace QVR
{
	Renderer::Renderer(VulkanContext& context)
		: m_vulkanContext(context)
	{
		
	}


	void Renderer::addPass(IPass* pass)
	{
		if (pass)
		{
			m_passes.push_back(pass);
		}
		else
		{
			throw std::runtime_error("Attempted to add a null pass to the renderer.");
		}
		std::cout << "Pass added to renderer!" << std::endl;
	}

	void Renderer::drawFrame()
	{
		for (auto& pass : m_passes)
		{
			if (pass)
			{
				pass->draw(); // Call the draw method of each pass
			}
			else
			{
				std::cerr << "Warning: Encountered a null pass in the renderer." << std::endl;
			}
		}
	}
}
