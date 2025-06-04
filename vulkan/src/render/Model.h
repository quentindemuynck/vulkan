#pragma once

#include <string>
#include <vector>
#include <vulkan/vulkan.h>
#include <tiny_obj_loader.h>
#include "Mesh.h"
#include "Material.h"
#include "assimp/matrix4x4.h"
#include "glm/gtx/string_cast.hpp"

struct aiScene;
struct aiMesh;

namespace QVR {
	class Renderer;
	class SwapChain;

    class Model {
    public:
        Model(Device& device, Renderer& renderer);
        ~Model();

        //void loadFromOBJ(const std::string& filepath);
        void loadFromGLTF(const std::string& filepath);
        void addMaterial(Material* material);

        std::vector<Material*> getMaterials() const
        {
            return m_MeshMaterials;
        }

        // Record draw calls: bind mesh material then draw its mesh
        void draw(
            VkCommandBuffer   cmd,
            VkPipelineLayout  pipelineLayout,
            SwapChain* swapchain,
            VkDescriptorSet* uboSets,
            uint32_t          currentFrame,
            bool              populateGBuffer = true
        );

        void cleanup();

        glm::mat4 getModelMatrix() const { return m_ModelMatrix; }
        glm::mat4& getModelMatrixRef() { return m_ModelMatrix; }

        void setModelMatrix(glm::mat4 modelMatrix) { m_ModelMatrix = modelMatrix; }
        void translate(const glm::vec3& delta);
        void rotate(float angleRadians, const glm::vec3& axis);
        void scale(const glm::vec3& factor);

    private:

        glm::mat4 m_ModelMatrix = glm::mat4(1.0f);
        Device& m_Device;

        std::vector<Mesh>         m_Meshes;
        std::vector<Material*>    m_MeshMaterials;

        std::string m_BaseDir;

        Renderer& m_Renderer;
        void processShapes(
            const tinyobj::attrib_t& attrib,
            const std::vector<tinyobj::shape_t>& shapes);

        void processMesh(aiMesh* mesh, const aiScene* scenePtr, const aiMatrix4x4& parentTransform);
    };

} // namespace QVR
