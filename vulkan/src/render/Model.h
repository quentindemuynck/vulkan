// Model.h
#pragma once

#include <string>
#include <vector>
#include <vulkan/vulkan.h>
#include <tiny_obj_loader.h>
#include "Mesh.h"
#include "Material.h"
#include "glm/gtx/string_cast.hpp"


struct aiScene;
struct aiMesh;

namespace QVR {
	class SwapChain;

	class Model {
    public:
        Model(Device& device);
        ~Model();

        // Load only .obj meshes via tinyobjloader
        void loadFromOBJ(const std::string& filepath);
        void loadFromGLTF(const std::string& filepath);

        // Assign a material (set of textures & descriptor set)
        void setMaterial(Material* material);
        Material getMaterial()
        {
            return *m_Material;
        }

        // Record draw calls: bind material then all meshes
        void draw(
            VkCommandBuffer   cmd,
            VkPipelineLayout  pipelineLayout,
            SwapChain* swapchain,
            VkDescriptorSet* uboSets,
            uint32_t          currentFrame,
            bool              populateGBuffer = true
        );
        
        // Free GPU buffers
        void cleanup();

        glm::mat4 getModelMatrix() const { return m_ModelMatrix; }
        glm::mat4& getModelMatrixRef()
        {
	        return m_ModelMatrix;
        }


        void setModelMatrix(glm::mat4 modelMatrix) { m_ModelMatrix = modelMatrix; }
        void translate(const glm::vec3& delta);
        void rotate(float angleRadians, const glm::vec3& axis);
        void scale(const glm::vec3& factor);

    private:
        static const glm::mat4 OBJ_TO_GLM;

        glm::mat4 m_ModelMatrix = glm::mat4(1.0f);
        Device& m_Device;
        std::vector<Mesh>     m_Meshes;
        Material* m_Material = nullptr;

        // Helper to convert tinyobj shapes into Mesh instances
        void processShapes(const tinyobj::attrib_t& attrib,
            const std::vector<tinyobj::shape_t>& shapes);

        void processMesh(aiMesh* mesh, const aiScene* scenePtr);
    };

} // namespace QVR

