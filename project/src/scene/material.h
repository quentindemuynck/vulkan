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
			~Material();
			// Disable copy and move semantics
			Material(const Material&) = delete;
			Material& operator=(const Material&) = delete;
			Material(Material&&) = delete;
			Material& operator=(Material&&) = delete;

			// Setters
			void setDiffuseTexture(Texture* texture);
			void setNormalTexture(Texture* texture);
			void setRoughnessTexture(Texture* texture);
			void setMetallicTexture(Texture* texture);


			// Getters
			Texture* getDiffuseTexture() const { return m_diffuseTexture; }
			Texture* getNormalTexture() const { return m_normalTexture; }
			Texture* getRoughnessTexture() const { return m_roughnessTexture; }
			Texture* getMetallicTexture() const { return m_metallicTexture; }


			VkDescriptorSet getDescriptorSet() const { return m_materialSet; }
			void buildDescriptorSet(const descriptors::DescriptorSetLayout& layout);

			static void DestroyDefaults();

		private:

			Texture* m_diffuseTexture{ nullptr };
			Texture* m_normalTexture{ nullptr };
			Texture* m_roughnessTexture{ nullptr };
			Texture* m_metallicTexture{ nullptr };

			static Texture* m_whiteAlbedo;
			static Texture* m_flatNormal;
			static Texture* m_midRough;
			static Texture* m_blackMetal;

			static void InitDefaults(VulkanContext* ctx);
			static bool IsDefault(Texture* t);
			static void DestroyIfOwned(Texture*& t);

			VulkanContext* m_context{ nullptr };
			VkDescriptorSet m_materialSet{ VK_NULL_HANDLE };
		};

	}
}