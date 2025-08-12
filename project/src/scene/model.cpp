#include "model.h"
#include <glm/gtc/matrix_transform.hpp> // Add this include to resolve glm::rotate


namespace QVR
{
	namespace scene
	{
        Model::Model(VulkanContext* context)
			: m_context(context)
        {
            createBuffers();
			m_context->getDeletionQueue().push([this]() {
				if (m_vertexBuffer) {
					m_vertexBuffer->destroy();
					delete m_vertexBuffer;
					m_vertexBuffer = nullptr;
				}
				if (m_indexBuffer) {
					m_indexBuffer->destroy();
					delete m_indexBuffer;
					m_indexBuffer = nullptr;
				}
				});
        }

        Model::Model(VulkanContext* context,
            const std::vector<util::Vertex>& vertices,
            const std::vector<uint32_t>& indices)
            : m_vertices(vertices)
            , m_indices(indices)
            , m_context(context)
        {
            createBuffers();
			m_context->getDeletionQueue().push([this]() {
				if (m_vertexBuffer) {
					m_vertexBuffer->destroy();
					delete m_vertexBuffer;
					m_vertexBuffer = nullptr;
				}
				if (m_indexBuffer) {
					m_indexBuffer->destroy();
					delete m_indexBuffer;
					m_indexBuffer = nullptr;
				}
				});
        }

        void Model::draw(VkCommandBuffer cmd,
            Pipeline* pipeline) const
        {
			if (!m_vertexBuffer || !m_indexBuffer)
			{
				throw std::runtime_error("Vertex or index buffer is not initialized.");
			}

            if (pipeline == nullptr)
            {
                throw std::runtime_error("Pipeline is not initialized.");
            }

			VkBuffer vertexBuffers[] = { m_vertexBuffer->getBuffer() };
			VkDeviceSize offsets[] = { 0 };
			vkCmdBindVertexBuffers(cmd, 0, 1, vertexBuffers, offsets);

			vkCmdBindIndexBuffer(cmd, m_indexBuffer->getBuffer(), 0, VK_INDEX_TYPE_UINT32);
            vkCmdDrawIndexed(cmd, static_cast<uint32_t>(m_indices.size()), 1, 0, 0, 0);
        }

        void Model::rotate(const glm::vec3 rotation)
        {
			m_rotation += rotation;
			m_rotation.x = fmod(m_rotation.x, 360.0f);
			m_rotation.y = fmod(m_rotation.y, 360.0f);
			m_rotation.z = fmod(m_rotation.z, 360.0f);
        }

        const glm::mat4x4 Model::getModelMatrix() const
        {
			glm::mat4x4 modelMatrix = glm::mat4(1.0f);
			modelMatrix = glm::translate(modelMatrix, m_position);
			modelMatrix = glm::rotate(modelMatrix, glm::radians(m_rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
			modelMatrix = glm::rotate(modelMatrix, glm::radians(m_rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
			modelMatrix = glm::rotate(modelMatrix, glm::radians(m_rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
			modelMatrix = glm::scale(modelMatrix, m_scale);
			return modelMatrix;
        }

        void Model::createBuffers()
        {
			VkDeviceSize vertexSize = sizeof(util::Vertex) * m_vertices.size();

			helper::Buffer* stagingBufferVertex = new helper::Buffer(
				vertexSize,
				VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
				VMA_MEMORY_USAGE_CPU_TO_GPU,
				m_context->getDeviceAllocator()
			);
			vmaSetAllocationName(m_context->getDeviceAllocator()->getAllocator(), stagingBufferVertex->getAllocation(), "stagingVertex");

            stagingBufferVertex->upload(m_vertices.data(), vertexSize);

            m_vertexBuffer = new helper::Buffer(
                vertexSize,
                VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                VMA_MEMORY_USAGE_AUTO,
                m_context->getDeviceAllocator()
            );
			vmaSetAllocationName(m_context->getDeviceAllocator()->getAllocator(), m_vertexBuffer->getAllocation(), "Vertex");


            m_vertexBuffer->copyData(stagingBufferVertex, vertexSize, *m_context->getCommandPool(), *m_context->getLogicalDeviceManager());

			stagingBufferVertex->destroy(); // Clean up the staging buffer after copying
			delete stagingBufferVertex; // Clean up the staging buffer
			stagingBufferVertex = nullptr;

            //INDEX

			VkDeviceSize indexSize = sizeof(uint32_t) * m_indices.size();

			helper::Buffer* stagingBufferIndex = new helper::Buffer(
                indexSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                VMA_MEMORY_USAGE_CPU_TO_GPU,
				m_context->getDeviceAllocator());

			stagingBufferIndex->upload(m_indices.data(), indexSize);
			vmaSetAllocationName(m_context->getDeviceAllocator()->getAllocator(), stagingBufferIndex->getAllocation(), "stagingIndex");


			m_indexBuffer = new helper::Buffer(
				indexSize,
				VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
				VMA_MEMORY_USAGE_AUTO,
                m_context->getDeviceAllocator()
            );
			vmaSetAllocationName(m_context->getDeviceAllocator()->getAllocator(), m_indexBuffer->getAllocation(), "Index");


			m_indexBuffer->copyData(stagingBufferIndex, indexSize, *m_context->getCommandPool(), *m_context->getLogicalDeviceManager());
			stagingBufferIndex->destroy(); // Clean up the staging buffer after copying
			delete stagingBufferIndex; // Clean up the staging buffer
			stagingBufferIndex = nullptr;

           
        }
	}
}