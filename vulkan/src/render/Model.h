// Model.h
#pragma once

#include <string>
#include <vector>
#include <vulkan/vulkan.h>
#include <tiny_obj_loader.h>
#include "Mesh.h"
#include "Material.h"

namespace QVR {

    class Model {
    public:
        Model(Device& device);
        ~Model();

        // Load only .obj meshes via tinyobjloader
        void loadFromOBJ(const std::string& filepath);

        // Assign a material (set of textures & descriptor set)
        void setMaterial(Material* material);

        // Record draw calls: bind material then all meshes
        void draw(VkCommandBuffer cmd, VkPipelineLayout layout);

        // Free GPU buffers
        void cleanup();

    private:
        Device& m_Device;
        std::vector<Mesh>     m_Meshes;
        Material* m_Material = nullptr;

        // Helper to convert tinyobj shapes into Mesh instances
        void processShapes(const tinyobj::attrib_t& attrib,
            const std::vector<tinyobj::shape_t>& shapes);
    };

} // namespace QVR

