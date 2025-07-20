#include "syncObjects.h"
namespace QVR
{
	namespace sync
	{
        syncObjects::syncObjects(VkDevice device,
            util::DeletionQueue& deletionQueue,
            int maxFramesInFlight)
        {
            m_inFlightFences.reserve(maxFramesInFlight);
            m_imageAvailableSemaphores.reserve(maxFramesInFlight);
            m_renderFinishedSemaphores.reserve(maxFramesInFlight);

            for (int i = 0; i < maxFramesInFlight; ++i) {
                m_inFlightFences.push_back(
                    new Fence(device, deletionQueue));
                m_imageAvailableSemaphores.push_back(
                    new Semaphore(device, deletionQueue));
                m_renderFinishedSemaphores.push_back(
                    new Semaphore(device, deletionQueue));
            }
        }

        syncObjects::~syncObjects()
        {
            for (auto* f : m_inFlightFences) {
                delete f;
            }
            for (auto* s : m_imageAvailableSemaphores) {
                delete s;
            }
            for (auto* s : m_renderFinishedSemaphores) {
                delete s;
            }

            m_inFlightFences.clear();
            m_imageAvailableSemaphores.clear();
            m_renderFinishedSemaphores.clear();
        }
	}
}