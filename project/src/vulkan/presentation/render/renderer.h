#pragma once
#include "vulkanContext.h"
#include "Ipass.h"

namespace QVR
{

	class Renderer final
	{
	public:
		Renderer(VulkanContext& context);
		Renderer(const Renderer&) = delete;
		Renderer(Renderer&&) = delete;
		Renderer& operator=(const Renderer&) = delete;
		Renderer& operator=(Renderer&&) = delete;
		virtual ~Renderer() = default;

		void addPass(IPass* pass); // Add a pass to the renderer
		void drawFrame();
	private:

		VulkanContext& m_vulkanContext;
		std::vector<IPass*> m_passes; // List of passes to render
	};
}
