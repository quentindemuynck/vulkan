#include "sampler.h"

namespace QVR
{
	namespace helper
	{
		Sampler::Sampler(VulkanContext* context)
			: m_context(context)
		{
			VkSamplerCreateInfo samplerInfo{};
			samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
			samplerInfo.magFilter = VK_FILTER_LINEAR;
			samplerInfo.minFilter = VK_FILTER_LINEAR;
			samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
			samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
			samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
			samplerInfo.anisotropyEnable = VK_TRUE;
			samplerInfo.maxAnisotropy = m_context->getPhysicalDeviceManager()->getVulkanLimits().maxAnisotropy;
			samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
			samplerInfo.unnormalizedCoordinates = VK_FALSE;
			samplerInfo.compareEnable = VK_FALSE;
			samplerInfo.compareOp = VK_COMPARE_OP_ALWAYS;
			samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
			samplerInfo.mipLodBias = 0.0f;
			samplerInfo.minLod = 0.0f;
			samplerInfo.maxLod = 0.0f;
			if (vkCreateSampler(m_context->getLogicalDeviceManager()->getLogicalDevice(), &samplerInfo, nullptr, &m_sampler) != VK_SUCCESS)
			{
				throw std::runtime_error("failed to create texture sampler!");
			}
			auto device = m_context->getLogicalDeviceManager()->getLogicalDevice();
			VkSampler h = m_sampler;
			m_context->getDeletionQueue().push([device, h]()
				{
					if (h != VK_NULL_HANDLE) vkDestroySampler(device, h, nullptr);
				});
		}

		void Sampler::destroySampler()
		{
			if (!m_sampler) return;
			if (!m_context) return;

			if (m_sampler != VK_NULL_HANDLE)
			{
				vkDestroySampler(m_context->getLogicalDeviceManager()->getLogicalDevice(), m_sampler, nullptr);
				m_sampler = VK_NULL_HANDLE;
				std::cout << "Sampler destroyed." << std::endl;
			}
		}
	}
}
