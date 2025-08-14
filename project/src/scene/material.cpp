#include "material.h"

namespace QVR
{
	namespace scene
	{
		Material::Material(VulkanContext* context)
			:m_context(context)
		{
		}

		void Material::buildDescriptorSet(const descriptors::DescriptorSetLayout& layout)
		{
			m_materialSet = m_context->getDescriptorAllocator()->allocateDescriptorSet(layout);
			
				descriptors::DescriptorWriter writer(layout, m_context->getLogicalDeviceManager());
			writer.writeImage(
				+descriptors::materialSet::diffuseTexture,
				*m_diffuseTexture->getImage(),
				m_diffuseTexture->getSampler()->getSampler());
			writer.update(m_materialSet, layout.getDescription());
		}
	}
}