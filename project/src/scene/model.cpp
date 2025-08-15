#include "model.h"
#include <glm/gtc/matrix_transform.hpp> // Add this include to resolve glm::rotate
#define TINYOBJLOADER_IMPLEMENTATION
#include <tiny_obj_loader.h>


namespace QVR
{
	namespace scene
	{
        Model::Model(VulkanContext* context)
			: m_context(context)
        {
            createBuffers();
			buildMvpDescriptorSets(descriptors::MVPSet::MVP(*context), m_perFrameMvpBuffers);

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
			buildMvpDescriptorSets(descriptors::MVPSet::MVP(*context), m_perFrameMvpBuffers);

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

        Model::Model(VulkanContext* context, const std::string filePath)
			: m_context(context)
        {
			loadModelFromFile(filePath);
			createBuffers();
			buildMvpDescriptorSets(descriptors::MVPSet::MVP(*context), m_perFrameMvpBuffers);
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

        Model::~Model()
        {
			delete m_material; // Clean up material if it was created
			m_material = nullptr; // Set material to nullptr to avoid dangling pointer

			if (m_vertexBuffer) 
			{
				delete m_vertexBuffer;
				m_vertexBuffer = nullptr;
			}

			if (m_indexBuffer)
			{
				delete m_indexBuffer;
				m_indexBuffer = nullptr;
			}

			for (auto& buffer : m_perFrameMvpBuffers)
			{
				if (buffer)
				{
					delete buffer;
					buffer = nullptr;
				}
			}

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
			glm::mat4 model(1.0f);

			model = glm::translate(model, m_position);

			model = glm::rotate(model, glm::radians(m_rotation.x), glm::vec3(1, 0, 0)); // pitch
			model = glm::rotate(model, glm::radians(m_rotation.y), glm::vec3(0, 1, 0)); // yaw
			model = glm::rotate(model, glm::radians(m_rotation.z), glm::vec3(0, 0, 1)); // roll

			model = glm::scale(model, m_scale);

			return model;
        }

        void Model::buildMvpDescriptorSets(const descriptors::DescriptorSetLayout& layout,
	        const std::vector<helper::Buffer*>& perFrameMvpBuffers)
        {
			m_mvpSets.resize(m_context->MAX_FRAMES_IN_FLIGHT);

			for (uint32_t i = 0; i < m_context->MAX_FRAMES_IN_FLIGHT; ++i)
			{
				m_mvpSets[i] = m_context->getDescriptorAllocator()->allocateDescriptorSet(layout);
				
					descriptors::DescriptorWriter writer(layout, m_context->getLogicalDeviceManager());
				writer.writeBuffer(descriptors::MVPSet::mvp, *perFrameMvpBuffers[i], 0, sizeof(util::MVP));
				writer.update(m_mvpSets[i], layout.getDescription());
			}
        }

		void Model::loadModelFromFile(const std::string& filePath)
		{
			tinyobj::attrib_t attrib;
			std::vector<tinyobj::shape_t> shapes;
			std::vector<tinyobj::material_t> materials;
			std::string err;
			std::string warn;

			if (!tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err, filePath.c_str())) {
				throw std::runtime_error(err);
			}

			if (!warn.empty()) {
				std::cout << "tinyobj warning: " << warn << std::endl;
			}

			m_indices.clear();
			m_vertices.clear();

			std::unordered_map<util::Vertex, uint32_t> uniqueVertices{};

			for (const auto& shape : shapes) {
				for (size_t i = 0; i < shape.mesh.indices.size(); i += 3) {
					util::Vertex v[3];

					// Loop over triangle vertices
					for (int j = 0; j < 3; j++) {
						auto index = shape.mesh.indices[i + j];

						v[j].pos = {
							attrib.vertices[3 * index.vertex_index + 0],
							attrib.vertices[3 * index.vertex_index + 1],
							attrib.vertices[3 * index.vertex_index + 2]
						};

						if (index.normal_index >= 0) {
							v[j].normal = {
								attrib.normals[3 * index.normal_index + 0],
								attrib.normals[3 * index.normal_index + 1],
								attrib.normals[3 * index.normal_index + 2]
							};
						}
						else {
							v[j].normal = { 0.0f, 0.0f, 0.0f }; // will normalize later
						}

						if (index.texcoord_index >= 0) {
							v[j].texCoord = {
								attrib.texcoords[2 * index.texcoord_index + 0],
								1.0f - attrib.texcoords[2 * index.texcoord_index + 1] // Vulkan flip
							};
						}
						else {
							v[j].texCoord = { 0.0f, 0.0f };
						}
					}

					glm::vec3 edge1 = v[1].pos - v[0].pos;
					glm::vec3 edge2 = v[2].pos - v[0].pos;
					glm::vec2 deltaUV1 = v[1].texCoord - v[0].texCoord;
					glm::vec2 deltaUV2 = v[2].texCoord - v[0].texCoord;

					float f = 1.0f / (deltaUV1.x * deltaUV2.y - deltaUV2.x * deltaUV1.y);

					glm::vec3 tangent{};
					tangent.x = f * (deltaUV2.y * edge1.x - deltaUV1.y * edge2.x);
					tangent.y = f * (deltaUV2.y * edge1.y - deltaUV1.y * edge2.y);
					tangent.z = f * (deltaUV2.y * edge1.z - deltaUV1.y * edge2.z);

					for (int j = 0; j < 3; j++) {
						v[j].tangent = tangent;

						if (uniqueVertices.count(v[j]) == 0) {
							uniqueVertices[v[j]] = static_cast<uint32_t>(m_vertices.size());
							m_vertices.push_back(v[j]);
						}

						m_indices.push_back(uniqueVertices[v[j]]);
					}
				}
			}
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


			// MVP

			for (uint32_t i = 0; i < m_context->MAX_FRAMES_IN_FLIGHT; ++i)
			{
				m_perFrameMvpBuffers.push_back(new helper::Buffer(
					sizeof(util::MVP),
					VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
					VMA_MEMORY_USAGE_CPU_TO_GPU,
					m_context->getDeviceAllocator()
				));

				m_context->getDeletionQueue().push([buffer = m_perFrameMvpBuffers.back()]() {
					buffer->destroy();
					});
			}
           
        }

        void Model::updateMvpBuffers(uint32_t currentImage, Camera* camera)
        {
			util::MVP mvp{};
			mvp.model = getModelMatrix();
			mvp.view = camera->getViewMatrix();
			mvp.projection = camera->getProjectionMatrix();
			auto& buffer = m_perFrameMvpBuffers[currentImage];
			buffer->upload(&mvp, sizeof(util::MVP));
        }
	}
}