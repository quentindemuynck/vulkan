#include "semaphore.h"

#include <iostream>
#include <ostream>
#include <stdexcept>

namespace QVR
{
	namespace sync
	{
		Semaphore::Semaphore(VkDevice device, util::DeletionQueue& deletionQueue)
			: m_device(device), m_deletionQueue(deletionQueue)
		{
			VkSemaphoreCreateInfo semaphoreInfo{};
			semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

			if (vkCreateSemaphore(m_device, &semaphoreInfo, nullptr, &m_semaphore) != VK_SUCCESS)
			{
				throw std::runtime_error("Failed to create semaphore!");
			}

			m_deletionQueue.push([this]() {
				if (m_semaphore != VK_NULL_HANDLE)
				{
					vkDestroySemaphore(m_device, m_semaphore, nullptr);
					m_semaphore = VK_NULL_HANDLE;
					std::cout << "Semaphore destroyed!" << std::endl;
				}
				});
		}

		Semaphore::~Semaphore()
		{
		}

		void Semaphore::reset()
		{
		}

	}
}
