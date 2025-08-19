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

		namespace lightSet
		{
			constexpr uint32_t invViewProjection = 0;
			constexpr uint32_t cameraPosition = 1;
			constexpr uint32_t albedoInput = 2;
			constexpr uint32_t normalInput = 3; 
			constexpr uint32_t roughnessInput = 4; 
			constexpr uint32_t metallicInput = 5;
			constexpr uint32_t depthInput = 6;
			constexpr uint32_t lightCount = 7;
			constexpr uint32_t directionalLights = 8;
			constexpr uint32_t pointLights = 9;
			constexpr uint32_t environmentMap = 10;
			constexpr uint32_t irradianceMap = 11;
			constexpr uint32_t shadowMap = 12;



			DescriptorSetLayout& Light(VulkanContext& context);
		}

		namespace blitSet
		{
			constexpr uint32_t inputImage = 0;

			DescriptorSetLayout& Blit(VulkanContext& context);
		}

		namespace equirectToCubeSet
		{
			constexpr uint32_t imageToConvert = 0;

			DescriptorSetLayout& EquirectToCubeSet(VulkanContext& context);
		}

		namespace shadowMapping
		{
			constexpr uint32_t lightViewProjection = 0;
			constexpr uint32_t lightView = 1;
			constexpr uint32_t lightProjection = 2;

			DescriptorSetLayout& shadowMapping(VulkanContext& context);

		}

		void DestroyGlobalDescriptorLayouts();
	}
}
