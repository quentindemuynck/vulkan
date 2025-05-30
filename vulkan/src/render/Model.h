// Model.h
#pragma once

#include <string>
#include <vector>
#include <vulkan/vulkan.h>
#include <tiny_obj_loader.h>
#include "Mesh.h"
#include "Material.h"
#include "glm/gtx/string_cast.hpp"

static const glm::mat4 ZtoY = glm::rotate(
    glm::mat4(1.0f),
    glm::radians(-90.0f),
    glm::vec3(1.0f, 0.0f, 0.0f)
);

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

        glm::mat4 getModelMatrix() const { return m_ModelMatrix * ZtoY; }
        glm::mat4& getModelMatrixRef()
        {
	        return m_ModelMatrix;
        }


        void setModelMatrix(glm::mat4 modelMatrix) { m_ModelMatrix = modelMatrix; }
        void translate(const glm::vec3& delta);
        void rotate(float angleRadians, const glm::vec3& axis);
        void scale(const glm::vec3& factor);

    private:
        glm::mat4 m_ModelMatrix = glm::mat4(1.0f);
        Device& m_Device;
        std::vector<Mesh>     m_Meshes;
        Material* m_Material = nullptr;

        // Helper to convert tinyobj shapes into Mesh instances
        void processShapes(const tinyobj::attrib_t& attrib,
            const std::vector<tinyobj::shape_t>& shapes);
    };

} // namespace QVR

