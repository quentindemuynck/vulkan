#pragma once
#include "sampler.h"

namespace QVR
{
	namespace samplers
	{
		helper::Sampler* normalSampler(VulkanContext* context);
		helper::Sampler* cubemapSampler(VulkanContext* context);
		helper::Sampler* shadowSampler(VulkanContext* context);

		void DeleteGlobalSamplers();
	}
}