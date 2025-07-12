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
	}

	void VulkanContext::shutdown()
	{
		m_deletionQueue.flush();
	}
}
