#include "material.h"
#include "samplers.h"

namespace QVR
{
	namespace scene
	{

		Texture* Material::m_whiteAlbedo = nullptr;
		Texture* Material::m_flatNormal = nullptr;
		Texture* Material::m_midRough = nullptr;
		Texture* Material::m_blackMetal = nullptr;
		Material::Material(VulkanContext* context)
			:m_context(context)
		{
			InitDefaults(context);

			m_diffuseTexture = m_whiteAlbedo;
			m_normalTexture = m_flatNormal;
			m_roughnessTexture = m_midRough;
			m_metallicTexture = m_blackMetal;
		}

		Material::~Material()
		{

		}

		void Material::setDiffuseTexture(Texture* texture)
		{
			if (!texture) return; 
			m_diffuseTexture = texture;
		}

		void Material::setNormalTexture(Texture* texture)
		{
			if (!texture) return;
			m_normalTexture = texture;
		}


		void Material::setRoughnessTexture(Texture* texture)
		{
			if (!texture) return;
			m_roughnessTexture = texture;
		}

		void Material::setMetallicTexture(Texture* texture)
		{
			if (!texture) return;
			m_metallicTexture = texture;
		}

		void Material::buildDescriptorSet(const descriptors::DescriptorSetLayout& layout)
		{
			m_materialSet = m_context->getDescriptorAllocator()->allocateDescriptorSet(layout);
			
				descriptors::DescriptorWriter writer(layout, m_context->getLogicalDeviceManager());
			writer.writeImage(
				descriptors::materialSet::diffuseTexture,
				*m_diffuseTexture->getImage(),
				samplers::normalSampler(m_context)->getSampler());

			writer.writeImage(
				descriptors::materialSet::normalTexture,
				*m_normalTexture->getImage(),
				samplers::normalSampler(m_context)->getSampler());

			writer.writeImage(
				descriptors::materialSet::roughnessTexture,
				*m_roughnessTexture->getImage(),
				samplers::normalSampler(m_context)->getSampler());

			writer.writeImage(
				descriptors::materialSet::metallicTexture,
				*m_metallicTexture->getImage(),
				samplers::normalSampler(m_context)->getSampler());

			writer.update(m_materialSet, layout.getDescription());
		}

		void Material::DestroyDefaults()
		{
			auto zap = [](Texture*& t) {
				if (!t) return;
				if (t->getImage()) t->getImage()->destroyImageAndAllocNow();
				delete t;
				t = nullptr;
				};
			zap(m_whiteAlbedo);
			zap(m_flatNormal);
			zap(m_midRough);
			zap(m_blackMetal);
		}

		void Material::InitDefaults(VulkanContext* ctx)
		{
			if (!m_whiteAlbedo) {
				m_whiteAlbedo = new Texture(ctx, 255, 255, 255, 255, TextureSemantic::Albedo);
				m_flatNormal = new Texture(ctx, 127, 127, 255, 255, TextureSemantic::Normal);
				m_midRough = new Texture(ctx, 127, 127, 127, 255, TextureSemantic::Roughness,
					ChannelPack::RGBAFrom(Channel::G, Channel::G, Channel::G, Channel::A));
				m_blackMetal = new Texture(ctx, 0, 0, 0, 255, TextureSemantic::Metallic,
					ChannelPack::RGBAFrom(Channel::B, Channel::B, Channel::B, Channel::A));
			}
		}

		bool Material::IsDefault(Texture* t)
		{
			return t == m_whiteAlbedo || t == m_flatNormal || t == m_midRough || t == m_blackMetal;
		}
	}
}