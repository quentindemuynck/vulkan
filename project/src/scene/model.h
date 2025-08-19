#pragma once
#include <vector>

#include "buffer.h"
#include "material.h"
#include "pipeline.h"
#include "structs.h"
#include "vulkanContext.h"

namespace QVR
{
	namespace scene
	{
		class Model final
		{
		public:
			Model(VulkanContext* context);
			Model(VulkanContext* context, const std::vector<util::Vertex>& vertices, const std::vector<uint32_t>& indices);
			Model(VulkanContext* context, const std::string filePath);

			~Model();
			Model(const Model&) = delete;
			Model& operator=(const Model&) = delete;
			Model(Model&&) = delete;
			Model& operator=(Model&&) = delete;

			void draw(VkCommandBuffer cmd,
				Pipeline* pipeline) const;

			void setPosition(const glm::vec3& position) { m_position = position; }
			void setRotation(const glm::vec3& rotation) { m_rotation = rotation; }
			void setScale(const glm::vec3& scale) { m_scale = scale; }

			void setMaterial(Material* material) { m_material = material; }

			void rotate(const glm::vec3 rotation);
			void move(const glm::vec3& offset) { m_position += offset; }
			void scale(const glm::vec3& scale) { m_scale *= scale; }

			const glm::vec3& getPosition() const { return m_position; }
			const glm::vec3& getRotation() const { return m_rotation; }
			const glm::vec3& getScale() const { return m_scale; }

			const glm::mat4x4 getModelMatrix() const;
			Material* getMaterial() const { return m_material; }

			void buildMvpDescriptorSets(const descriptors::DescriptorSetLayout & layout,
				const std::vector<helper::Buffer*>&perFrameMvpBuffers);

			VkDescriptorSet getMvpSet(uint32_t frame) const { return m_mvpSets[frame]; }
			void updateMvpBuffers(uint32_t currentImage, Camera* camera);

			std::vector<util::Vertex> getVertices() const
			{
				return m_vertices;
			}

		private:

			void loadModelFromFile(const std::string& filePath);

			glm::vec3 m_position{ 0.0f, 0.0f, 0.0f };
			glm::vec3 m_rotation{ 0.0f, 0.0f, 0.0f };
			glm::vec3 m_scale{ 1.0f, 1.0f, 1.0f };

			void createBuffers();
			VulkanContext* m_context{ nullptr };

			std::vector<util::Vertex> m_vertices = {
			
				{{-0.5f, -0.5f,  0.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f}},
				{{ 0.5f, -0.5f,  0.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 0.0f}, {1.0f, 0.0f}},
				{{ 0.5f,  0.5f,  0.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 0.0f}, {1.0f, 1.0f}},
				{{-0.5f,  0.5f,  0.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 1.0f}},

		
				{{-0.5f, -0.5f, -0.5f}, {0.0f, 0.0f, -1.0f}, {-1.0f, 0.0f, 0.0f}, {0.0f, 0.0f}},
				{{ 0.5f, -0.5f, -0.5f}, {0.0f, 0.0f, -1.0f}, {-1.0f, 0.0f, 0.0f}, {1.0f, 0.0f}},
				{{ 0.5f,  0.5f, -0.5f}, {0.0f, 0.0f, -1.0f}, {-1.0f, 0.0f, 0.0f}, {1.0f, 1.0f}},
				{{-0.5f,  0.5f, -0.5f}, {0.0f, 0.0f, -1.0f}, {-1.0f, 0.0f, 0.0f}, {0.0f, 1.0f}}
			};

			std::vector<uint32_t> m_indices = {
				0, 1, 2, 2, 3, 0,
				4, 5, 6, 6, 7, 4
			};

			helper::Buffer* m_vertexBuffer{ nullptr };
			helper::Buffer* m_indexBuffer{ nullptr };
			std::vector<helper::Buffer*> m_perFrameMvpBuffers{};

			Material* m_material;

			std::vector<VkDescriptorSet> m_mvpSets;
		};
	}
}
