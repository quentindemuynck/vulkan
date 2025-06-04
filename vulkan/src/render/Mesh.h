// Mesh.h
#pragma once
#include <vector>
#include <vulkan/vulkan.h>
#include "../src/core/Device.h"
#include "helpers.h" // For Vertex struct
namespace QVR {

    class Mesh {
    public:
        Mesh(Device& device, const std::vector<Vertex>& verts, const std::vector<uint32_t>& idx);
        Mesh(Mesh&& other) noexcept;
        Mesh& operator=(Mesh&& other) noexcept;

        // Disable copy semantics
        Mesh(const Mesh&) = delete;
        Mesh& operator=(const Mesh&) = delete;
        ~Mesh();

        void bind(VkCommandBuffer cmd);
        void draw(VkCommandBuffer cmd);

    private:
        Device& m_Device;
        VkBuffer       m_VertexBuffer = VK_NULL_HANDLE;
        VkDeviceMemory m_VertexMemory = VK_NULL_HANDLE;
        VkBuffer       m_IndexBuffer = VK_NULL_HANDLE;
        VkDeviceMemory m_IndexMemory = VK_NULL_HANDLE;
        uint32_t       m_IndexCount = 0;

        void createVertexBuffer(const std::vector<Vertex>& verts);
        void createIndexBuffer(const std::vector<uint32_t>& idx);

        void cleanup();
    };
}
