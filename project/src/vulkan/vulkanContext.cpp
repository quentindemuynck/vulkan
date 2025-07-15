#include "vulkanContext.h"

namespace QVR
{
	VulkanContext::VulkanContext(GLFWwindow* window)
	{
		init(window);
	}

	VulkanContext::~VulkanContext()
	{
		shutdown();
		

		delete m_debugMessenger;
		m_debugMessenger = nullptr;

		delete m_instanceManager;
		m_instanceManager = nullptr;

		delete m_windowSurface;
		m_windowSurface = nullptr;

		delete m_physicalDeviceManager;
		m_physicalDeviceManager = nullptr;

		delete m_logicalDeviceManager;
		m_logicalDeviceManager = nullptr;

		delete m_swapChain;
		m_swapChain = nullptr;

	}

	void VulkanContext::init(GLFWwindow* window)
	{

#ifdef NDEBUG
		const bool enableValidationLayers = false;
#else
		const bool enableValidationLayers = true;
#endif

		m_instanceManager = new InstanceManager(m_deletionQueue, enableValidationLayers);
		m_debugMessenger = new DebugMessenger(m_deletionQueue, enableValidationLayers, m_instanceManager->getInstance());
		m_windowSurface = new WindowSurface(m_deletionQueue, m_instanceManager->getInstance(), window);
		m_physicalDeviceManager = new PhysicalDeviceManager(m_deletionQueue, m_instanceManager->getInstance(), m_windowSurface->getSurface());
		m_logicalDeviceManager = new LogicalDeviceManager(m_deletionQueue, m_physicalDeviceManager, m_instanceManager, enableValidationLayers);
		m_swapChain = new SwapChain(m_deletionQueue, m_physicalDeviceManager, m_windowSurface, m_logicalDeviceManager);
	}

	void VulkanContext::shutdown()
	{
		m_deletionQueue.flush();
	}
}
