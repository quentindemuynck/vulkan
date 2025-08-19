#include "samplers.h"

namespace 
{
	std::once_flag g_onceNormalSampler, g_onceCubemapSampler, g_onceShadowSampler;

	QVR::helper::Sampler* g_normalSampler;
	QVR::helper::Sampler* g_cubemapSampler;
	QVR::helper::Sampler* g_shadowSampler;
}


namespace QVR
{
	namespace samplers
	{
		helper::Sampler* normalSampler(VulkanContext* context)
		{
			std::call_once(g_onceNormalSampler, [&]
			{
					g_normalSampler = new QVR::helper::Sampler(context);
			});

			return  g_normalSampler;
		}

		helper::Sampler* cubemapSampler(VulkanContext* context)
		{
			std::call_once(g_onceCubemapSampler, [&]
				{
					g_cubemapSampler = new helper::Sampler(context, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE);
				});

			return g_cubemapSampler;
		}

		helper::Sampler* shadowSampler(VulkanContext* context)
		{
			std::call_once(g_onceShadowSampler, [&]
				{
					g_shadowSampler = new helper::Sampler(context, VK_SAMPLER_ADDRESS_MODE_REPEAT, VK_TRUE);
				});

			return g_shadowSampler;
		}

		void DeleteGlobalSamplers()
		{
			delete g_normalSampler;
			delete g_cubemapSampler;
			delete g_shadowSampler;
		}
	}
}