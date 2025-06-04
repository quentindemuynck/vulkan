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

    Mesh::Mesh(Mesh&& other) noexcept
        : m_Device(other.m_Device),
        m_VertexBuffer(other.m_VertexBuffer),
        m_VertexMemory(other.m_VertexMemory),
        m_IndexBuffer(other.m_IndexBuffer),
        m_IndexMemory(other.m_IndexMemory),
        m_IndexCount(other.m_IndexCount)
    {
        other.m_VertexBuffer = VK_NULL_HANDLE;
        other.m_VertexMemory = VK_NULL_HANDLE;
        other.m_IndexBuffer = VK_NULL_HANDLE;
        other.m_IndexMemory = VK_NULL_HANDLE;
        other.m_IndexCount = 0;
    }

    Mesh& Mesh::operator=(Mesh&& other) noexcept {
        if (this != &other) {
            cleanup();

            // Steal handles
            m_VertexBuffer = other.m_VertexBuffer;
            m_VertexMemory = other.m_VertexMemory;
            m_IndexBuffer = other.m_IndexBuffer;
            m_IndexMemory = other.m_IndexMemory;
            m_IndexCount = other.m_IndexCount;

            other.m_VertexBuffer = VK_NULL_HANDLE;
            other.m_VertexMemory = VK_NULL_HANDLE;
            other.m_IndexBuffer = VK_NULL_HANDLE;
            other.m_IndexMemory = VK_NULL_HANDLE;
            other.m_IndexCount = 0;
        }
        return *this;
    }

    Mesh::~Mesh() {
        cleanup();
    }

    void Mesh::bind(VkCommandBuffer cmd) {

        if (m_VertexBuffer == VK_NULL_HANDLE) {
            std::cerr << "Error: m_VertexBuffer == VK_NULL_HANDLE when binding!\n";
        }
        if (m_IndexBuffer == VK_NULL_HANDLE) {
            std::cerr << "Error: m_IndexBuffer == VK_NULL_HANDLE when binding!\n";
        }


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

    void Mesh::cleanup()
    {
        if (m_IndexBuffer != VK_NULL_HANDLE) {
            vkDestroyBuffer(m_Device.logical(), m_IndexBuffer, nullptr);
            m_IndexBuffer = VK_NULL_HANDLE;
        }
        if (m_IndexMemory != VK_NULL_HANDLE) {
            vkFreeMemory(m_Device.logical(), m_IndexMemory, nullptr);
            m_IndexMemory = VK_NULL_HANDLE;
        }
        if (m_VertexBuffer != VK_NULL_HANDLE) {
            vkDestroyBuffer(m_Device.logical(), m_VertexBuffer, nullptr);
            m_VertexBuffer = VK_NULL_HANDLE;
        }
        if (m_VertexMemory != VK_NULL_HANDLE) {
            vkFreeMemory(m_Device.logical(), m_VertexMemory, nullptr);
            m_VertexMemory = VK_NULL_HANDLE;
        }
    }
} // namespace QVR
