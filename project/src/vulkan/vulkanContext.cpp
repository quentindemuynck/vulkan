#include "vulkanContext.h"

namespace QVR
{
	VulkanContext::VulkanContext()
	{
		init();
	}

	VulkanContext::~VulkanContext()
	{
		shutdown();
		delete m_physicalDeviceManager;
		m_physicalDeviceManager = nullptr;

		delete m_debugMessenger;
		m_debugMessenger = nullptr;

		delete m_instanceManager;
		m_instanceManager = nullptr;

		delete m_logicalDeviceManager;
		m_logicalDeviceManager = nullptr;
	}

	void VulkanContext::init()
	{

#ifdef NDEBUG
		const bool enableValidationLayers = false;
#else
		const bool enableValidationLayers = true;
#endif

		m_instanceManager = new InstanceManager(m_deletionQueue, enableValidationLayers);
		m_debugMessenger = new DebugMessenger(m_deletionQueue, enableValidationLayers, m_instanceManager->getInstance());
		m_physicalDeviceManager = new PhysicalDeviceManager(m_deletionQueue, m_instanceManager->getInstance());
		m_logicalDeviceManager = new LogicalDeviceManager(m_deletionQueue, m_physicalDeviceManager, m_instanceManager, enableValidationLayers);
	}

	void VulkanContext::shutdown()
	{
		m_deletionQueue.flush();
	}
}
