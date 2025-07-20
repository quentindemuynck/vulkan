#pragma once
#include "fence.h"
#include "semaphore.h"

namespace QVR
{
	namespace sync
	{
		class syncObjects final
		{
		public:
			syncObjects(VkDevice device, util::DeletionQueue& deletionQueue,const int maxFramesInFlight);
			~syncObjects();
			syncObjects(const syncObjects&) = delete;
			syncObjects(syncObjects&&) = delete;
			syncObjects& operator=(const syncObjects&) = delete;
			syncObjects& operator=(syncObjects&&) = delete;
			const std::vector<Fence*>&
				getInFlightFences() const { return m_inFlightFences; }

			const std::vector<Semaphore*>&
				getImageAvailableSemaphores() const { return m_imageAvailableSemaphores; }

			const std::vector<Semaphore*>&
				getRenderFinishedSemaphores() const { return m_renderFinishedSemaphores; }
		private:
			std::vector<Fence*>     m_inFlightFences{};
			std::vector<Semaphore*> m_imageAvailableSemaphores{};
			std::vector<Semaphore*> m_renderFinishedSemaphores{};
		};
	}
}
