#pragma once
#include "texture.h"
#include "descriptorSetLayout.h"
#include "descriptorWriter.h"
#include "descriptorSets.h"


namespace QVR
{
	namespace scene
	{

		class Material
		{
		public:
			Material(VulkanContext* context);
			~Material() = default;
			// Disable copy and move semantics
			Material(const Material&) = delete;
			Material& operator=(const Material&) = delete;
			Material(Material&&) = delete;
			Material& operator=(Material&&) = delete;

			// Setters
			void setDiffuseTexture(Texture* texture) { m_diffuseTexture = texture; }
			Texture* getDiffuseTexture() const { return m_diffuseTexture; }
			VkDescriptorSet getDescriptorSet() const { return m_materialSet; }
			void buildDescriptorSet(const descriptors::DescriptorSetLayout& layout);


		private:

			Texture* m_diffuseTexture{ nullptr };
			VulkanContext* m_context{ nullptr };
			VkDescriptorSet m_materialSet{ VK_NULL_HANDLE };
		};

	}
}