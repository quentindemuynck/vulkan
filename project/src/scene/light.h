#pragma once
#include <cstdint>
#include <glm/glm.hpp>
#include <vector>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>


namespace QVR
{
	namespace scene
	{
		struct AABB;

		enum class LightType : uint32_t { Directional = 0, Point = 1 };

		struct alignas(16) LightHeaderGPU
		{
			uint32_t dirCount;
			uint32_t pointCount;
			uint32_t _pad0, _pad1;
		};

		struct alignas(16) DirectionalLightGPU
		{
			glm::vec3 color;      float intensity; // 16
			glm::vec3 direction;	float _padDir; // 32
			glm::mat4 lightVP; // 96 bytes total so far
		};

		struct alignas(16) PointLightGPU
		{
			glm::vec3 color;      float intensity;   
			glm::vec3 position;   float range;       
			float invRange;		glm::vec2 _pad;
		};


		class ILight
		{
		public:
			virtual ~ILight() = default;
			virtual LightType type() const = 0;
			virtual bool enabled() const { return true; }
		};

		class DirectionalLight final : public ILight
		{

		public:
			glm::vec3 color{ 1.0f };
			float     intensity{ 1.0f };
			glm::vec3 direction{ 0,-1,0 };
			glm::mat4 lightVP{ 1.0f };

			LightType type() const override { return LightType::Directional; }

			DirectionalLightGPU gpu() const
			{
				DirectionalLightGPU g{};
				g.color = color; g.intensity = intensity;
				g.direction = glm::normalize(direction);
				g.lightVP = lightVP;
				return g;
			}
		};

		class PointLight final : public ILight
		{
		public:
			glm::vec3 color{ 1.0f };
			float     intensity{ 1.0f };   
			glm::vec3 position{ 0.0f };
			float     range{ 0.0f };      

			LightType type() const override { return LightType::Point; }

			PointLightGPU gpu() const {
				PointLightGPU g{};
				g.color = color; g.intensity = intensity;
				g.position = position; g.range = range;
				const float eps = 1e-4f;
				g.invRange = (range > eps) ? 1.0f / range : 0.0f;
				return g;
			}
		};

		struct GpuLightBuffer
		{
			LightHeaderGPU header{};
			std::vector<DirectionalLightGPU> directionLights;
			std::vector<PointLightGPU> pointLights;
		};

		struct LightMatrices {
			glm::mat4 view;
			glm::mat4 proj;
			glm::mat4 viewProj;
		};

		LightMatrices computeDirectionalLightMatrices(const AABB& sceneAABB,
			const glm::vec3& lightDirWorld,   // direction FROM light TOWARD scene
			float paddingWorld = 0.01f,       // extra margin in world units
			int shadowMapRes = 2048,          // for optional stabilization
			bool stabilize = true);
	}
} // namespace QVR