#include "material.h"

namespace QVR
{
	namespace scene
	{
		Material::Material(VulkanContext* context)
			:m_context(context)
		{
			m_diffuseTexture = new Texture(m_context, 255, 255, 255, 255, TextureSemantic::Albedo);
			m_normalTexture = new Texture(m_context, 127, 127, 255, 255, TextureSemantic::Normal);
			m_roughnessTexture = new Texture(m_context, 127, 127, 127, 255, TextureSemantic::Roughness, ChannelPack::RGBAFrom(Channel::G, Channel::G, Channel::G ,Channel::A));
			m_metallicTexture = new Texture(m_context, 0, 0, 0, 255, TextureSemantic::Metallic, ChannelPack::RGBAFrom(Channel::B, Channel::B, Channel::B, Channel::A));
		}

		Material::~Material()
		{
			if (m_diffuseTexture)
			{
				delete m_diffuseTexture;
				m_diffuseTexture = nullptr;
			}

			if (m_normalTexture)
			{
				delete m_normalTexture;
				m_normalTexture = nullptr;
			}


			if (m_roughnessTexture)
			{
				delete m_roughnessTexture;
				m_roughnessTexture = nullptr;
			}

			if (m_metallicTexture)
			{
				delete m_metallicTexture;
				m_metallicTexture = nullptr;
			}
		}

		void Material::setDiffuseTexture(Texture* texture)
		{
			if (!texture) return; 

			if (m_diffuseTexture) {
				delete m_diffuseTexture;
				m_diffuseTexture = nullptr;
			}
			m_diffuseTexture = texture;
		}

		void Material::setNormalTexture(Texture* texture)
		{
			if (!texture) return;
			if (m_normalTexture) {
				delete m_normalTexture;
				m_normalTexture = nullptr;
			}
			m_normalTexture = texture;
		}


		void Material::setRoughnessTexture(Texture* texture)
		{
			if (!texture) return;
			if (m_roughnessTexture) {
				delete m_roughnessTexture;
				m_roughnessTexture = nullptr;
			}
			m_roughnessTexture = texture;
		}

		void Material::setMetallicTexture(Texture* texture)
		{
			if (!texture) return;
			if (m_metallicTexture) {
				delete m_metallicTexture;
				m_metallicTexture = nullptr;
			}
			m_metallicTexture = texture;
		}

		void Material::buildDescriptorSet(const descriptors::DescriptorSetLayout& layout)
		{
			m_materialSet = m_context->getDescriptorAllocator()->allocateDescriptorSet(layout);
			
				descriptors::DescriptorWriter writer(layout, m_context->getLogicalDeviceManager());
			writer.writeImage(
				descriptors::materialSet::diffuseTexture,
				*m_diffuseTexture->getImage(),
				m_diffuseTexture->getSampler()->getSampler());

			writer.writeImage(
				descriptors::materialSet::normalTexture,
				*m_normalTexture->getImage(),
				m_normalTexture->getSampler()->getSampler());

			writer.writeImage(
				descriptors::materialSet::roughnessTexture,
				*m_roughnessTexture->getImage(),
				m_roughnessTexture->getSampler()->getSampler());

			writer.writeImage(
				descriptors::materialSet::metallicTexture,
				*m_metallicTexture->getImage(),
				m_metallicTexture->getSampler()->getSampler());

			writer.update(m_materialSet, layout.getDescription());
		}
	}
}