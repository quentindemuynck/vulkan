// Mesh.cpp
#include "Mesh.h"
#include <stdexcept>

namespace QVR {

    Mesh::Mesh(Device& device,
        const std::vector<Vertex>& verts,
        const std::vector<uint32_t>& idx)
        : m_Device(device),
        m_IndexCount(static_cast<uint32_t>(idx.size()))
    {
        createVertexBuffer(verts);
        createIndexBuffer(idx);
    }

    Mesh::~Mesh() {
        vkDestroyBuffer(m_Device.logical(), m_VertexBuffer, nullptr);
        vkFreeMemory(m_Device.logical(), m_VertexMemory, nullptr);
        vkDestroyBuffer(m_Device.logical(), m_IndexBuffer, nullptr);
        vkFreeMemory(m_Device.logical(), m_IndexMemory, nullptr);
    }

    void Mesh::bind(VkCommandBuffer cmd) {
        VkBuffer buffers[] = { m_VertexBuffer };
        VkDeviceSize offsets[] = { 0 };
        vkCmdBindVertexBuffers(cmd, 0, 1, buffers, offsets);
        vkCmdBindIndexBuffer(cmd, m_IndexBuffer, 0, VK_INDEX_TYPE_UINT32);
    }

    void Mesh::draw(VkCommandBuffer cmd) {
        vkCmdDrawIndexed(cmd, m_IndexCount, 1, 0, 0, 0);
    }

    void Mesh::createVertexBuffer(const std::vector<Vertex>& verts) {
        VkDeviceSize bufferSize = sizeof(verts[0]) * verts.size();
        VkBuffer stagingBuffer;

        VkDeviceMemory stagingBufferMemory;
        m_Device.createBuffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, stagingBuffer, stagingBufferMemory);

        void* data;
        vkMapMemory(m_Device.logical(), stagingBufferMemory, 0, bufferSize, 0, &data);
        memcpy(data, verts.data(), (size_t)bufferSize);
        vkUnmapMemory(m_Device.logical(), stagingBufferMemory);

        m_Device.createBuffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, m_VertexBuffer, m_VertexMemory);

        m_Device.copyBuffer(stagingBuffer, m_VertexBuffer, bufferSize);

        vkDestroyBuffer(m_Device.logical(), stagingBuffer, nullptr);
        vkFreeMemory(m_Device.logical(), stagingBufferMemory, nullptr);
    }

    void Mesh::createIndexBuffer(const std::vector<uint32_t>& idx) {
        VkDeviceSize bufferSize = sizeof(idx[0]) * idx.size();
        VkBuffer stagingBuffer;
        VkDeviceMemory stagingBufferMemory;
        m_Device.createBuffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, stagingBuffer, stagingBufferMemory);
        void* data;
        vkMapMemory(m_Device.logical(), stagingBufferMemory, 0, bufferSize, 0, &data);
        memcpy(data, idx.data(), (size_t)bufferSize);
        vkUnmapMemory(m_Device.logical(), stagingBufferMemory);
        m_Device.createBuffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, m_IndexBuffer, m_IndexMemory);
        m_Device.copyBuffer(stagingBuffer, m_IndexBuffer, bufferSize);
        vkDestroyBuffer(m_Device.logical(), stagingBuffer, nullptr);
        vkFreeMemory(m_Device.logical(), stagingBufferMemory, nullptr);
    }

} // namespace QVR
