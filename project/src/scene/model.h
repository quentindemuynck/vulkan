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

			~Model() = default;
			Model(const Model&) = delete;
			Model& operator=(const Model&) = delete;
			Model(Model&&) = delete;
			Model& operator=(Model&&) = delete;

			void draw(VkCommandBuffer cmd,
				Pipeline* pipeline) const;

		private:
			void createBuffers();
			VulkanContext* m_context{ nullptr };

			const std::vector<util::Vertex> m_vertices = 
			{
				{{-0.5f, -0.5f}, {1.0f, 0.0f, 0.0f}},
				{{0.5f, -0.5f}, {0.0f, 1.0f, 0.0f}},
				{{0.5f, 0.5f}, {0.0f, 0.0f, 1.0f}},
				{{-0.5f, 0.5f}, {1.0f, 1.0f, 1.0f}}
			};

			const std::vector<uint32_t> m_indices = { 0, 1, 2, 2, 3, 0 };

			helper::Buffer* m_vertexBuffer{ nullptr };
			helper::Buffer* m_indexBuffer{ nullptr };

			std::vector<Material*> m_materials;
		};
	}
}
