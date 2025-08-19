#pragma once
#include <vulkan/vulkan_core.h>

#include "logicalDeviceManager.h"
#include "vulkanContext.h"

namespace QVR
{
	namespace helper
	{
		class Sampler final
		{
		public:
			Sampler(VulkanContext* context, VkSamplerAddressMode adressMode = VK_SAMPLER_ADDRESS_MODE_REPEAT, VkBool32 compareOp = VK_FALSE);
			~Sampler() = default;
			Sampler(const Sampler&) = delete;
			Sampler(Sampler&&) = delete;
			Sampler& operator=(const Sampler&) = delete;
			Sampler& operator=(Sampler&&) = delete;
			VkSampler getSampler() const { return m_sampler; }
			void destroySampler();

		private:

			VulkanContext* m_context{ nullptr };
			VkSampler m_sampler{ VK_NULL_HANDLE };
		};
	}
}
