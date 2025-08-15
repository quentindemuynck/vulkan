#include "descriptorSets.h"

#include "descriptorSetLayout.h"
#include "vulkanContext.h"

namespace
{
	std::once_flag g_onceMvp, g_onceMat;
	QVR::descriptors::DescriptorSetLayout* g_mvp = nullptr;
	QVR::descriptors::DescriptorSetLayout* g_material = nullptr;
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
	}
}
