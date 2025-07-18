#include "syncObjects.h"
namespace QVR
{
	namespace sync
	{
		syncObjects::syncObjects(VkDevice device, util::DeletionQueue& deletionQueue)
		{
			m_inFlightFence = new Fence(device, deletionQueue);
			m_imageAvailableSemaphore = new Semaphore(device, deletionQueue);
			m_renderFinishedSemaphore = new Semaphore(device, deletionQueue);
		}

		syncObjects::~syncObjects()
		{
			delete m_inFlightFence;
			delete m_imageAvailableSemaphore;
			delete m_renderFinishedSemaphore;

			m_inFlightFence = nullptr;
			m_imageAvailableSemaphore = nullptr;
			m_renderFinishedSemaphore = nullptr;
		}
	}
}