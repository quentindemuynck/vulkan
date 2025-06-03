// Model.cpp
#include "Model.h"
#include <stdexcept>
#include <iostream>
#include <unordered_map>

#include "SwapChain.h"

//Used this because I couldnt manage to rotate my camera accordingly
const glm::mat4 QVR::Model::OBJ_TO_GLM = glm::rotate(
    glm::mat4(1.0f),
    glm::radians(-90.0f),        // rotate -90° around X
    glm::vec3(1.0f, 0.0f, 0.0f)
);

static const glm::mat3 OBJ_TO_GLM_3 = glm::mat3(glm::rotate(
    glm::mat4(1.0f),
    glm::radians(-90.0f),
    glm::vec3(1.0f, 0.0f, 0.0f)
));

namespace QVR {

    Model::Model(Device& device)
        : m_Device(device)
    {
    }

    Model::~Model() {
        cleanup();
    }

    void Model::loadFromOBJ(const std::string& filepath) {
        tinyobj::attrib_t attrib;
        std::vector<tinyobj::shape_t> shapes;
        std::vector<tinyobj::material_t> materials;
        std::string warn, err;

        bool ret = tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err, filepath.c_str());
        if (!warn.empty())
            std::cerr << "tinyobj warning: " << warn << '\n';
        if (!err.empty())
            throw std::runtime_error("tinyobj error: " + err);
        if (!ret)
            throw std::runtime_error("Failed to load OBJ file: " + filepath);

        processShapes(attrib, shapes);
    }

    void Model::processShapes(const tinyobj::attrib_t& attrib,
        const std::vector<tinyobj::shape_t>& shapes) {
        for (const auto& shape : shapes) {
            std::vector<QVR::Vertex> vertices;
            std::vector<uint32_t> indices;
            vertices.reserve(shape.mesh.indices.size());
            indices.reserve(shape.mesh.indices.size());

            // Map to avoid duplicate vertices
            std::unordered_map<size_t, uint32_t> indexMap;

            for (const auto& idx : shape.mesh.indices) {
                size_t key = (static_cast<size_t>(idx.vertex_index) << 32)
                    | (static_cast<size_t>(idx.normal_index) << 16)
                    | static_cast<size_t>(idx.texcoord_index);
                auto it = indexMap.find(key);
                if (it != indexMap.end()) {
                    indices.push_back(it->second);
                }
                else {
                    QVR::Vertex vertex{};
                    // Positions
                    vertex.pos =
                    {
                        attrib.vertices[3 * idx.vertex_index + 0],
                        attrib.vertices[3 * idx.vertex_index + 1],
                        attrib.vertices[3 * idx.vertex_index + 2]
                    };

                    vertex.texCoord =
                    {
                        attrib.texcoords[2 * idx.texcoord_index + 0],
                        1.0f - attrib.texcoords[2 * idx.texcoord_index + 1]
                    };

                    vertex.color = { 1.0f, 1.0f, 1.0f };

                    uint32_t newIndex = static_cast<uint32_t>(vertices.size());
                    vertices.push_back(vertex);
                    indices.push_back(newIndex);
                    indexMap[key] = newIndex;
                }
            }

            m_Meshes.emplace_back(m_Device, vertices, indices);
        }
    }

    void Model::setMaterial(Material* material) {
        m_Material = material;
    }

    void Model::draw(
        VkCommandBuffer   cmd,
        VkPipelineLayout  pipelineLayout,
        SwapChain* swapchain,
        VkDescriptorSet* uboSets,        // array of set-0 (camera UBO) per frame
        uint32_t          currentFrame,
        bool              populateGBuffer
    ) {
        // === SUBPASS 0: DEPTH?ONLY PREPASS ===
        if (!populateGBuffer) {
            //
            // 1) Bind camera UBO at set 0
            //
            vkCmdBindDescriptorSets(
                cmd,
                VK_PIPELINE_BIND_POINT_GRAPHICS,
                pipelineLayout,
                /*firstSet=*/ 0,
                /*descriptorSetCount=*/ 1,
                &uboSets[currentFrame],
                /*dynamicOffsetCount=*/ 0,
                nullptr
            );

            //
            // 2) Push model matrix via push?constant (offset = 0, size = sizeof(glm::mat4))
            //
            const glm::mat4& M = getModelMatrixRef();
            vkCmdPushConstants(
                cmd,
                pipelineLayout,
                VK_SHADER_STAGE_VERTEX_BIT,
                /*offset=*/ 0,
                /*size=*/   sizeof(glm::mat4),
                &M
            );

            //
            // 3) Set dynamic viewport + scissor to cover the full swapchain extent
            //
            VkExtent2D extent = swapchain->getSwapChainExtent();
            VkViewport vp{};
            vp.x = 0.0f;
            vp.y = 0.0f;
            vp.width = float(extent.width);
            vp.height = float(extent.height);
            vp.minDepth = 0.0f;
            vp.maxDepth = 1.0f;
            vkCmdSetViewport(cmd, 0, 1, &vp);

            VkRect2D sc{};
            sc.offset = { 0, 0 };
            sc.extent = extent;
            vkCmdSetScissor(cmd, 0, 1, &sc);

            //
            // 4) Bind each mesh’s vertex/index buffers and draw
            //
            for (auto& mesh : m_Meshes) {
                mesh.bind(cmd);
                mesh.draw(cmd);
            }
            // Done with depth?only pass for this model
            return;
        }

        // === SUBPASS 1: G-BUFFER PASS (TEXTURED) ===

        //
        // 1) (Re-)bind camera UBO at set 0
        //
        vkCmdBindDescriptorSets(
            cmd,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            pipelineLayout,
            /*firstSet=*/ 0,
            /*descriptorSetCount=*/ 1,
            &uboSets[currentFrame],
            /*dynamicOffsetCount=*/ 0,
            nullptr
        );

        //
        // 2) Bind this model’s “material” descriptor set (albedo sampler) at set 1
        //
        VkDescriptorSet materialDS = m_Material->getDescriptorSet();
        vkCmdBindDescriptorSets(
            cmd,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            pipelineLayout,
            /*firstSet=*/ 1,
            /*descriptorSetCount=*/ 1,
            &materialDS,
            0,
            nullptr
        );

        //
        // 3) Push the model matrix again via push-constant
        //
        {
            const glm::mat4& M = getModelMatrixRef();
            vkCmdPushConstants(
                cmd,
                pipelineLayout,
                VK_SHADER_STAGE_VERTEX_BIT,
                /*offset=*/ 0,
                /*size=*/   sizeof(glm::mat4),
                &M
            );
        }

        //
        // 4) Set dynamic viewport + scissor again (full screen)
        //
        {
            VkExtent2D extent = swapchain->getSwapChainExtent();
            VkViewport vp{};
            vp.x = 0.0f;
            vp.y = 0.0f;
            vp.width = float(extent.width);
            vp.height = float(extent.height);
            vp.minDepth = 0.0f;
            vp.maxDepth = 1.0f;
            vkCmdSetViewport(cmd, 0, 1, &vp);

            VkRect2D sc{};
            sc.offset = { 0, 0 };
            sc.extent = extent;
            vkCmdSetScissor(cmd, 0, 1, &sc);
        }

        //
        // 5) Bind vertex/index buffers and draw each mesh
        //
        for (auto& mesh : m_Meshes) {
            mesh.bind(cmd);
            mesh.draw(cmd);
        }
    }




    void Model::cleanup() {
        // Mesh destructor handles buffer cleanup
        m_Meshes.clear();
    }

    void Model::translate(const glm::vec3& delta) {
        glm::vec3 d = OBJ_TO_GLM_3 * delta;
        m_ModelMatrix = glm::translate(glm::mat4(1.0f), d) * m_ModelMatrix;
    }

    void Model::rotate(float angleRadians, const glm::vec3& axis) {
        glm::vec3 a = glm::normalize(OBJ_TO_GLM_3 * axis);
        m_ModelMatrix = glm::rotate(glm::mat4(1.0f), angleRadians, a) * m_ModelMatrix;
    }

    void Model::scale(const glm::vec3& factor) {
        glm::vec3 s = OBJ_TO_GLM_3 * factor;
        m_ModelMatrix = glm::scale(glm::mat4(1.0f), s) * m_ModelMatrix;
    }

} // namespace QVR
