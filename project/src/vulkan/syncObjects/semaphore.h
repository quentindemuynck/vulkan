#pragma once
#include <vulkan/vulkan_core.h>
#include "structs.h"

namespace QVR
{
	namespace sync
	{
		class Semaphore final
		{
		public:
			Semaphore(VkDevice device, util::DeletionQueue& deletionQueue);
			~Semaphore();
			Semaphore(const Semaphore&) = delete;
			Semaphore(Semaphore&&) = delete;
			Semaphore& operator=(const Semaphore&) = delete;
			Semaphore& operator=(Semaphore&&) = delete;
			VkSemaphore get() const { return m_semaphore; }
			void reset();
		private:
			VkSemaphore m_semaphore{ VK_NULL_HANDLE };
			VkDevice m_device{ VK_NULL_HANDLE };
			util::DeletionQueue& m_deletionQueue;
		};
	}
}