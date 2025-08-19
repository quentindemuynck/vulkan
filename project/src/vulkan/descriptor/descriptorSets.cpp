#include "descriptorSets.h"

#include "descriptorSetLayout.h"
#include "vulkanContext.h"

namespace
{
	std::once_flag g_onceMvp, g_onceMat, g_onceLighting, g_onceBlit, g_onceEquirectToCube, g_onceShadowMapping;

	QVR::descriptors::DescriptorSetLayout* g_blit = nullptr;
	QVR::descriptors::DescriptorSetLayout* g_mvp = nullptr;
	QVR::descriptors::DescriptorSetLayout* g_material = nullptr;
	QVR::descriptors::DescriptorSetLayout* g_lighting = nullptr;
	QVR::descriptors::DescriptorSetLayout* g_equirectToCube = nullptr;
	QVR::descriptors::DescriptorSetLayout* g_shadowMapping = nullptr;

}

namespace QVR
{
	namespace descriptors
	{
		namespace MVPSet
		{
			DescriptorSetLayout& MVP(VulkanContext& context)
			{
				std::call_once(g_onceMvp, [&] 
					{
					descriptors::SetlayoutDescription d{};
					d.setIndex = 0;
					d.bindings.push_back({
					  descriptors::MVPSet::mvp,
					  descriptors::BindingType::UniformBuffer, 1,
					  VK_SHADER_STAGE_VERTEX_BIT
						});
					g_mvp = new descriptors::DescriptorSetLayout(
						context.getLogicalDeviceManager()->getLogicalDevice(), d, context.getDeletionQueue());
					});
				return *g_mvp;
			}
		}

		namespace materialSet
		{
			DescriptorSetLayout& Material(VulkanContext& context)
			{
				std::call_once(g_onceMat, [&] {
					descriptors::SetlayoutDescription d{};
					d.setIndex = 1;
					d.bindings.push_back({
					  descriptors::materialSet::diffuseTexture,
					  descriptors::BindingType::CombinedImageSampler, 1,
					  VK_SHADER_STAGE_FRAGMENT_BIT
						});

					d.bindings.push_back({
					descriptors::materialSet::normalTexture,
							descriptors::BindingType::CombinedImageSampler, 1,
					 VK_SHADER_STAGE_FRAGMENT_BIT
						});

					d.bindings.push_back({
						descriptors::materialSet::roughnessTexture,
							descriptors::BindingType::CombinedImageSampler, 1,
						VK_SHADER_STAGE_FRAGMENT_BIT
						});
					d.bindings.push_back({
						descriptors::materialSet::metallicTexture,
							descriptors::BindingType::CombinedImageSampler, 1,
						VK_SHADER_STAGE_FRAGMENT_BIT
						});

					g_material = new descriptors::DescriptorSetLayout(
						context.getLogicalDeviceManager()->getLogicalDevice(), d, context.getDeletionQueue());
					});
				return *g_material;
			}
		}

		namespace lightSet
		{
			DescriptorSetLayout& Light(VulkanContext& context)
			{
				std::call_once(g_onceLighting, [&] {
					descriptors::SetlayoutDescription d{};
					d.setIndex = 2;
					d.bindings.push_back({
					  descriptors::lightSet::invViewProjection,
					  descriptors::BindingType::UniformBuffer, 1,
					  VK_SHADER_STAGE_FRAGMENT_BIT
						});

					d.bindings.push_back({
					  descriptors::lightSet::cameraPosition,
					  descriptors::BindingType::UniformBuffer, 1,
					  VK_SHADER_STAGE_FRAGMENT_BIT
						});


					d.bindings.push_back({
							 descriptors::lightSet::albedoInput,
							 descriptors::BindingType::CombinedImageSampler, 1,
							 VK_SHADER_STAGE_FRAGMENT_BIT
						});

					d.bindings.push_back({
							 descriptors::lightSet::normalInput,
							 descriptors::BindingType::CombinedImageSampler, 1,
							 VK_SHADER_STAGE_FRAGMENT_BIT
						});

					d.bindings.push_back({
						 descriptors::lightSet::roughnessInput,
						 descriptors::BindingType::CombinedImageSampler, 1,
						 VK_SHADER_STAGE_FRAGMENT_BIT
						});

					d.bindings.push_back({
						descriptors::lightSet::metallicInput,
							 descriptors::BindingType::CombinedImageSampler, 1,
							 VK_SHADER_STAGE_FRAGMENT_BIT
						});

					d.bindings.push_back({
						descriptors::lightSet::depthInput,
							 descriptors::BindingType::CombinedImageSampler, 1,
							 VK_SHADER_STAGE_FRAGMENT_BIT
						});
					d.bindings.push_back({
						descriptors::lightSet::lightCount,
							 descriptors::BindingType::UniformBuffer, 1,
							 VK_SHADER_STAGE_FRAGMENT_BIT
						});

					d.bindings.push_back({
						descriptors::lightSet::directionalLights,
							 descriptors::BindingType::StorageBuffer, 1,
							 VK_SHADER_STAGE_FRAGMENT_BIT
						});

					d.bindings.push_back({
						descriptors::lightSet::pointLights,
							 descriptors::BindingType::StorageBuffer, 1,
							 VK_SHADER_STAGE_FRAGMENT_BIT
						});

					d.bindings.push_back({
						descriptors::lightSet::environmentMap,
						descriptors::BindingType::CombinedImageSampler, 1,
						VK_SHADER_STAGE_FRAGMENT_BIT
						});

					d.bindings.push_back({
						descriptors::lightSet::irradianceMap,
						descriptors::BindingType::CombinedImageSampler, 1,
						VK_SHADER_STAGE_FRAGMENT_BIT
						});

					d.bindings.push_back({
						descriptors::lightSet::shadowMap,
						descriptors::BindingType::CombinedImageSampler, 1,
						VK_SHADER_STAGE_FRAGMENT_BIT
						});

					g_lighting = new descriptors::DescriptorSetLayout(
						context.getLogicalDeviceManager()->getLogicalDevice(), d, context.getDeletionQueue());
					});
				return *g_lighting;
			}
		}

		namespace blitSet
		{
			DescriptorSetLayout& Blit(VulkanContext& context)
			{
				std::call_once(g_onceBlit, [&] {
					descriptors::SetlayoutDescription d{};
					d.setIndex = 3;
					d.bindings.push_back({
					  descriptors::blitSet::inputImage,
					  descriptors::BindingType::CombinedImageSampler, 1,
					  VK_SHADER_STAGE_FRAGMENT_BIT
						});

					g_blit = new descriptors::DescriptorSetLayout(
						context.getLogicalDeviceManager()->getLogicalDevice(), d, context.getDeletionQueue());
					});
				return *g_blit;
			}
		}

		namespace equirectToCubeSet
		{
			DescriptorSetLayout& EquirectToCubeSet(VulkanContext& context)
			{
				std::call_once(g_onceEquirectToCube, [&] {
					descriptors::SetlayoutDescription d{};
					d.setIndex = 4;
					d.bindings.push_back({
					  descriptors::equirectToCubeSet::imageToConvert,
					  descriptors::BindingType::CombinedImageSampler, 1,
					  VK_SHADER_STAGE_FRAGMENT_BIT
						});

					g_equirectToCube = new descriptors::DescriptorSetLayout(
						context.getLogicalDeviceManager()->getLogicalDevice(), d, context.getDeletionQueue());
					});
				return *g_equirectToCube;
			}
		}

		DescriptorSetLayout& shadowMapping::shadowMapping(VulkanContext& context)
		{
			std::call_once(g_onceShadowMapping, [&] {
				descriptors::SetlayoutDescription d{};
				d.setIndex = 5;
				d.bindings.push_back({
				  descriptors::shadowMapping::lightViewProjection,
				  descriptors::BindingType::UniformBuffer, 1,
				  VK_SHADER_STAGE_VERTEX_BIT
					});

				d.bindings.push_back({
				  descriptors::shadowMapping::lightView,
				  descriptors::BindingType::UniformBuffer, 1,
				  VK_SHADER_STAGE_VERTEX_BIT
					});

				d.bindings.push_back({
				  descriptors::shadowMapping::lightProjection,
				  descriptors::BindingType::UniformBuffer, 1,
				  VK_SHADER_STAGE_VERTEX_BIT
					});

				g_shadowMapping = new descriptors::DescriptorSetLayout(
					context.getLogicalDeviceManager()->getLogicalDevice(), d, context.getDeletionQueue());
				});
			return *g_shadowMapping;
		}

		void DestroyGlobalDescriptorLayouts()
		{
			delete g_equirectToCube;  g_equirectToCube = nullptr;
			delete g_blit;            g_blit = nullptr;
			delete g_lighting;        g_lighting = nullptr;
			delete g_material;        g_material = nullptr;
			delete g_mvp;             g_mvp = nullptr;
			delete g_shadowMapping;	  g_shadowMapping = nullptr;
		}
	}
}
