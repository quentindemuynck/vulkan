#pragma once  
#include "buffer.h"
#include "vulkanContext.h"  
#include "Ipass.h"  
#include "commandPool.h"  
#include "syncObjects.h"
#include "scene/scene.h"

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
		virtual ~Renderer();  
	
		void addPass(IPass* pass); // Add a pass to the renderer  
		void drawFrame();
	private:  
	
		const int MAX_FRAMES_IN_FLIGHT = 2; // Maximum number of frames in flight
	
		bool beginDrawing(VkCommandBuffer commandBuffer);  
		void endDrawing(VkCommandBuffer commandBuffer);
	
		void beginPass(IPass* pass);
		void endPass();

		VulkanContext& m_vulkanContext;  
		CommandPool* m_commandPool; // Command pool for command buffers  
		std::vector<IPass*> m_passes; // List of passes to render
		sync::syncObjects* m_syncObjects; // Synchronization objects for rendering
	
		uint32_t m_imageIndex;
		uint32_t m_currentFrame = 0;
	};  
}
