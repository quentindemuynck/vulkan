#pragma once
#include <vulkan/vulkan_core.h>
#include "structs.h"

namespace QVR
{
	namespace sync
	{
		class Fence
		{
		public:
			Fence(VkDevice device, util::DeletionQueue& deletionQueue, bool signaled = true);
			~Fence();
			Fence(const Fence&) = delete;
			Fence(Fence&&) = delete;
			Fence& operator=(const Fence&) = delete;
			Fence& operator=(Fence&&) = delete;
			VkFence get() const { return m_fence; }
			void reset();
			void wait(uint64_t timeout = UINT64_MAX);
		private:
			VkFence m_fence{ VK_NULL_HANDLE };
			VkDevice m_device{ VK_NULL_HANDLE };
			util::DeletionQueue& m_deletionQueue;
		};
	}
}