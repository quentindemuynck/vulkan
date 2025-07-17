#pragma once  
#include "vulkanContext.h"  
#include "Ipass.h"  
#include "commandPool.h"  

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

	void beginDrawing(VkCommandBuffer commandBuffer, uint32_t imageIndex);  
	void endDrawing(VkCommandBuffer commandBuffer);

	VulkanContext& m_vulkanContext;  
	CommandPool* m_commandPool; // Command pool for command buffers  
	std::vector<IPass*> m_passes; // List of passes to render  
};  
}
