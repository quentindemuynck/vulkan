#pragma once
#include "model.h"
#include "assimp/matrix4x4.h"
#include "light.h"

namespace QVR
{
	namespace scene
	{
		struct AABB
		{
			glm::vec3 min{ FLT_MAX,  FLT_MAX,  FLT_MAX };
			glm::vec3 max{ -FLT_MAX, -FLT_MAX, -FLT_MAX };

			void expand(const glm::vec3& p)
			{
				min = glm::min(min, p);
				max = glm::max(max, p);
			}
			bool valid() const {
				return (min.x <= max.x) && (min.y <= max.y) && (min.z <= max.z);
			}
		};

		inline void getAABBCorners(const AABB& a, glm::vec3 out[8]) {
			const glm::vec3& mn = a.min;
			const glm::vec3& mx = a.max;
			out[0] = { mn.x, mn.y, mn.z };
			out[1] = { mx.x, mn.y, mn.z };
			out[2] = { mn.x, mx.y, mn.z };
			out[3] = { mx.x, mx.y, mn.z };
			out[4] = { mn.x, mn.y, mx.z };
			out[5] = { mx.x, mn.y, mx.z };
			out[6] = { mn.x, mx.y, mx.z };
			out[7] = { mx.x, mx.y, mx.z };
		}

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
			std::vector<DirectionalLight>& getDirectionalLights() { return m_directionalLights; }

			void fillGpuLightBuffer(VulkanContext* context);

			void updateGpuBuffers_NoResize(VulkanContext* context);

			helper::Buffer* getlightCountBuffer() const { return m_lightCountBuffer; }
			helper::Buffer* getPointLightsBuffer() const { return m_pointLightsBuffer; }
			helper::Buffer* getDirectionalLightBuffer() const { return m_directionalLightBuffer; }

			void calculateAABBB();
			AABB getAABB();


		private:

			void loadFromFile(VulkanContext* context, const std::string& filePath, std::vector<Material*>& materials, std::vector<Texture*>& textureVector);

			AABB computeLocalAABBFromVertices(const std::vector<glm::vec3>& verts);

			std::vector<scene::Model*> m_models;

			std::vector<PointLight> m_pointLights;
			std::vector<DirectionalLight> m_directionalLights;

			GpuLightBuffer m_gpuLightBufferData;
			helper::Buffer* m_lightCountBuffer{ nullptr }; // Buffer to hold the GPU light data
			helper::Buffer* m_pointLightsBuffer{ nullptr }; // Buffer to hold the GPU light data
			helper::Buffer* m_directionalLightBuffer{ nullptr }; // Buffer to hold the GPU light data

			AABB m_sceneAABB;

		};
	}
}
