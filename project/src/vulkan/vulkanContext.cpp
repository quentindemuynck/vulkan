#include "vulkanContext.h"

namespace QVR
{
	VulkanContext::VulkanContext(Window* window)
	{
		init(window);
	}

	VulkanContext::~VulkanContext()
	{
		shutdown();

		delete m_descriptorAllocator;
		m_descriptorAllocator = nullptr;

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

		delete m_deviceAllocator;
		m_deviceAllocator = nullptr;

		delete m_swapChain;
		m_swapChain = nullptr;

		delete m_commandPool;
		m_commandPool = nullptr;

	}

	void VulkanContext::init(Window* window)
	{

#ifdef NDEBUG
		const bool enableValidationLayers = false;
#else
		const bool enableValidationLayers = true;
#endif

		m_instanceManager = new InstanceManager(m_deletionQueue, enableValidationLayers);
		m_debugMessenger = new DebugMessenger(m_deletionQueue, enableValidationLayers, m_instanceManager->getInstance());
		m_windowSurface = new WindowSurface(m_deletionQueue, m_instanceManager->getInstance(), window->getWindow());
		m_physicalDeviceManager = new PhysicalDeviceManager(m_deletionQueue, m_instanceManager->getInstance(), m_windowSurface->getSurface());
		m_logicalDeviceManager = new LogicalDeviceManager(m_deletionQueue, m_physicalDeviceManager, m_instanceManager, enableValidationLayers);
		m_deviceAllocator = new helper::DeviceAllocator(m_logicalDeviceManager, m_physicalDeviceManager, m_instanceManager, m_deletionQueue);
		m_swapChain = new SwapChain(m_deletionQueue, m_physicalDeviceManager, m_windowSurface, m_logicalDeviceManager, window);
		m_commandPool = new CommandPool(*m_physicalDeviceManager, *m_logicalDeviceManager, m_deletionQueue, MAX_FRAMES_IN_FLIGHT);
		m_descriptorAllocator = new descriptors::DescriptorAllocator(m_logicalDeviceManager, m_deletionQueue, 0, 512);
	}

	void VulkanContext::shutdown()
	{
		m_deletionQueue.flush();
	}
}
