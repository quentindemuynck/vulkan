#include "model.h"

namespace QVR
{
	namespace scene
	{
        Model::Model(VulkanContext* context)
			: m_context(context)
        {
            createBuffers();
        }

        Model::Model(VulkanContext* context,
            const std::vector<util::Vertex>& vertices,
            const std::vector<uint32_t>& indices)
            : m_vertices(vertices)
            , m_indices(indices)
            , m_context(context)
        {
            createBuffers();
        }

        void Model::draw(VkCommandBuffer cmd,
            Pipeline* pipeline) const
        {
			//if (!m_vertexBuffer || !m_indexBuffer)
			//{
			//	throw std::runtime_error("Vertex or index buffer is not initialized.");
			//}

            if (pipeline == nullptr)
            {
                throw std::runtime_error("Pipeline is not initialized.");
            }

			VkBuffer vertexBuffers[] = { m_vertexBuffer->getBuffer() };
			VkDeviceSize offsets[] = { 0 };
			vkCmdBindVertexBuffers(cmd, 0, 1, vertexBuffers, offsets);

			//vkCmdBindIndexBuffer(cmd, m_indexBuffer->getBuffer(), 0, VK_INDEX_TYPE_UINT32);
            vkCmdDraw(cmd, static_cast<uint32_t>(m_vertices.size()), 1,
                0, 0);
        }

        void Model::createBuffers()
        {
            m_vertexBuffer = new helper::Buffer(
                sizeof(util::Vertex) * m_vertices.size(),
                VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                VMA_MEMORY_USAGE_CPU_TO_GPU,
                m_context->getDeletionQueue(),
                m_context->getDeviceAllocator()
            );

            m_vertexBuffer->upload(m_vertices.data(), sizeof(util::Vertex) * m_vertices.size());
        }
	}
}