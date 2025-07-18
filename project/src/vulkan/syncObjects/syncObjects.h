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
			syncObjects(VkDevice device, util::DeletionQueue& deletionQueue);
			~syncObjects();
			syncObjects(const syncObjects&) = delete;
			syncObjects(syncObjects&&) = delete;
			syncObjects& operator=(const syncObjects&) = delete;
			syncObjects& operator=(syncObjects&&) = delete;

			Fence* getInFlightFence() const { return m_inFlightFence; }
			Semaphore* getImageAvailableSemaphore() const { return m_imageAvailableSemaphore; }
			Semaphore* getRenderFinishedSemaphore() const { return m_renderFinishedSemaphore; }
		private:
			Fence* m_inFlightFence{ nullptr };
			Semaphore* m_imageAvailableSemaphore{ nullptr };
			Semaphore* m_renderFinishedSemaphore{ nullptr };
		};
	}
}
