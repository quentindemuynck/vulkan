#pragma once
#include <cstdint>
#include <mutex>

#include "descriptorSetLayout.h"
#include "vulkanContext.h"

namespace QVR
{
	namespace descriptors
	{
		namespace MVPSet
		{
			constexpr std::uint32_t mvp = 0;
			DescriptorSetLayout& MVP(VulkanContext& context);
		}

		namespace materialSet
		{
			constexpr uint32_t diffuseTexture = 0;
			constexpr uint32_t normalTexture = 1;
			constexpr uint32_t roughnessTexture = 2;
			constexpr uint32_t metallicTexture = 3;
			DescriptorSetLayout& Material(VulkanContext& context);
		}
	}
}
