#include "fence.h"

#include <iostream>
#include <ostream>
#include <stdexcept>

namespace QVR
{
	namespace sync
	{
		Fence::Fence(VkDevice device, util::DeletionQueue& deletionQueue, bool signaled)
			: m_device(device), m_deletionQueue(deletionQueue)
		{
			VkFenceCreateInfo fenceInfo{};
			fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;

			if (signaled)
			{
				fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT; // otherwise we immediatly wait
			}

			if (vkCreateFence(m_device, &fenceInfo, nullptr, &m_fence) != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to create fence!");
			}

			m_deletionQueue.push([this]() {
				if (m_fence != VK_NULL_HANDLE)
				{
					vkDestroyFence(m_device, m_fence, nullptr);
					m_fence = VK_NULL_HANDLE;
					std::cout << "Fence destroyed!" << std::endl;
				}
				});

			std::cout << "Fence created!" << std::endl;
		}

		Fence::~Fence()
		{
		}

		void Fence::reset()
		{
			if (vkResetFences(m_device, 1, &m_fence) != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to reset fence!");
			}
			std::cout << "Fence reset!" << std::endl;
		}

		void Fence::wait(uint64_t timeout)
		{
			if (vkWaitForFences(m_device, 1, &m_fence, VK_TRUE, timeout) != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to wait for fence!");
			}
		}
	}
}
