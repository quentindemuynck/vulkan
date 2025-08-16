#pragma once
#include "model.h"
#include "assimp/matrix4x4.h"
#include "light.h"

namespace QVR
{
	namespace scene
	{
		class Scene final
		{
		public:
			Scene(std::vector<scene::Model*> models);
			Scene(VulkanContext* context, const std::string& filePath, std::vector<Material*>& materials, std::vector<Texture*>& textureVector );
			Scene() = default; // Default constructor

			~Scene();
			// Disable copy and move semantics
			Scene(const Scene&) = delete;
			Scene& operator=(const Scene&) = delete;
			Scene(Scene&&) = delete;
			Scene& operator=(Scene&&) = delete;
			void addModel(scene::Model* model);
			void removeModel(scene::Model* model);
			const std::vector<scene::Model*>& getModels() const { return m_models; }
			void clearModels() { m_models.clear(); }

			void addPointLight(PointLight light);
			void addDirectionalLight(DirectionalLight light);

			const std::vector<PointLight>& getPointLights() const { return m_pointLights; }
			const std::vector<DirectionalLight>& getDirectionalLights() const { return m_directionalLights; }

			void fillGpuLightBuffer(VulkanContext* context);

			helper::Buffer* getlightCountBuffer() const { return m_lightCountBuffer; }
			helper::Buffer* getPointLightsBuffer() const { return m_pointLightsBuffer; }
			helper::Buffer* getDirectionalLightBuffer() const { return m_directionalLightBuffer; }


		private:

			void loadFromFile(VulkanContext* context, const std::string& filePath, std::vector<Material*>& materials, std::vector<Texture*>& textureVector);

			std::vector<scene::Model*> m_models;

			std::vector<PointLight> m_pointLights;
			std::vector<DirectionalLight> m_directionalLights;

			GpuLightBuffer m_gpuLightBufferData;
			helper::Buffer* m_lightCountBuffer{ nullptr }; // Buffer to hold the GPU light data
			helper::Buffer* m_pointLightsBuffer{ nullptr }; // Buffer to hold the GPU light data
			helper::Buffer* m_directionalLightBuffer{ nullptr }; // Buffer to hold the GPU light data

		};
	}
}
