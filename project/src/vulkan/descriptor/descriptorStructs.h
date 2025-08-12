#pragma once
#include <cstdint>
#include <vector>
#include <vulkan/vulkan_core.h>

namespace QVR
{
	namespace descriptors
	{
		enum class BindingType 
		{
			Sampler, CombinedImageSampler, SampledImage, StorageImage,
			UniformBuffer, StorageBuffer,
			UniformTexel, StorageTexel,
			UniformBufferDynamic, StorageBufferDynamic,
			Accel, InlineUniform
		};

		constexpr VkDescriptorType bindingTypeToVulkan(BindingType type) 
		{
			switch (type) 
			{
				case BindingType::Sampler:               return VK_DESCRIPTOR_TYPE_SAMPLER;
				case BindingType::CombinedImageSampler:  return VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
				case BindingType::SampledImage:          return VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
				case BindingType::StorageImage:          return VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
				case BindingType::UniformBuffer:         return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
				case BindingType::StorageBuffer:         return VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
				case BindingType::UniformTexel:          return VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER;
				case BindingType::StorageTexel:          return VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER;
				case BindingType::UniformBufferDynamic:  return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
				case BindingType::StorageBufferDynamic:  return VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC;
				case BindingType::Accel:                 return VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR;
				case BindingType::InlineUniform:         return VK_DESCRIPTOR_TYPE_INLINE_UNIFORM_BLOCK;
			}
			return VK_DESCRIPTOR_TYPE_MAX_ENUM;
		}

		constexpr bool isBuffer(BindingType type)
		{
			switch (type) 
			{
			case BindingType::UniformBuffer:
			case BindingType::StorageBuffer:
			case BindingType::UniformTexel:
			case BindingType::StorageTexel:
			case BindingType::UniformBufferDynamic:
			case BindingType::StorageBufferDynamic: return true;
			default: return false;
			}
		}

		struct Binding
		{
			uint32_t            binding;
			BindingType    type;
			uint32_t            count = 1;
			VkShaderStageFlags  stages = VK_SHADER_STAGE_ALL;
			std::vector<VkSampler> immutableSamplers{};
			VkDescriptorBindingFlags flags = 0;
		};

		struct SetlayoutDescription
		{
			uint32_t setIndex = 0;
			std::vector<Binding> bindings;
		};
	}	
}

