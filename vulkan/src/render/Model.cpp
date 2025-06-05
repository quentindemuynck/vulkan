#include "Model.h"
#include <stdexcept>
#include <iostream>
#include <unordered_map>
#include <functional>

#include "SwapChain.h"

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include "Renderer.h"

namespace QVR {

    Model::Model(Device& device, Renderer& renderer)
        : m_Device(device), m_Renderer(renderer)
    {
    }

    Model::~Model() {
        cleanup();
    }

    //void Model::loadFromOBJ(const std::string& filepath) {
    //    tinyobj::attrib_t attrib;
    //    std::vector<tinyobj::shape_t> shapes;
    //    std::vector<tinyobj::material_t> materials;
    //    std::string warn, err;
    //
    //    bool ret = tinyobj::LoadObj(
    //        &attrib, &shapes, &materials,
    //        &warn, &err,
    //        filepath.c_str()
    //    );
    //
    //    if (!warn.empty())
    //        std::cerr << "tinyobj warning: " << warn << '\n';
    //    if (!err.empty())
    //        throw std::runtime_error("tinyobj error: " + err);
    //    if (!ret)
    //        throw std::runtime_error("Failed to load OBJ file: " + filepath);
    //
    //
    //    m_Meshes.clear();
    //    m_MeshMaterials.clear();
    //    processShapes(attrib, shapes);
    //}

    void Model::loadFromGLTF(const std::string& filepath) {
        // Compute the parent directory of 'filepath'
        {
            std::filesystem::path p(filepath);
            std::string parent = p.parent_path().string();
            if (!parent.empty()) {
                m_BaseDir = parent + "/";
            }
            else {
                m_BaseDir.clear();
            }
        }

        Assimp::Importer importer;
        const unsigned int assimpFlags =
            aiProcess_Triangulate
            | aiProcess_GenSmoothNormals
            | aiProcess_CalcTangentSpace
            | aiProcess_JoinIdenticalVertices;

        const aiScene* scene = importer.ReadFile(filepath, assimpFlags);
        if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene->mRootNode) {
            std::cerr << "ERROR::ASSIMP:: " << importer.GetErrorString() << std::endl;
            throw std::runtime_error("Failed to load glTF file: " + filepath);
        }

        // Clear any previously loaded meshes & materials
        m_Meshes.clear();
        m_MeshMaterials.clear();

        std::function<void(aiNode*, const aiScene*, const aiMatrix4x4&)> processNode;
        processNode = [&](aiNode* node, const aiScene* scenePtr, const aiMatrix4x4& parentTransform) {
            // Combine this node's local transform with its parent
            aiMatrix4x4 globalTransform = parentTransform * node->mTransformation;

            // If this node has meshes, process each one with globalTransform
            for (unsigned int i = 0; i < node->mNumMeshes; ++i) {
                aiMesh* mesh = scenePtr->mMeshes[node->mMeshes[i]];
                processMesh(mesh, scenePtr, globalTransform);
            }

            // Recurse for each child, passing down globalTransform as the new “parent”
            for (unsigned int c = 0; c < node->mNumChildren; ++c) {
                processNode(node->mChildren[c], scenePtr, globalTransform);
            }
            };

        // Start recursion with the identity matrix
        aiMatrix4x4 identity; 
        processNode(scene->mRootNode, scene, identity);
    }

    void Model::processMesh(aiMesh* mesh,
        const aiScene* scenePtr,
        const aiMatrix4x4& accumulatedTransform)
    {
        std::vector<Vertex>   vertices;
        std::vector<uint32_t> indices;
        vertices.reserve(mesh->mNumVertices);
        indices.reserve(mesh->mNumFaces * 3);


        for (unsigned int v = 0; v < mesh->mNumVertices; ++v) {
            Vertex vert{};

            // Apply the full, recursive transform chain:
            aiVector3D aiPos = accumulatedTransform * mesh->mVertices[v];
            vert.pos = { aiPos.x, aiPos.y, aiPos.z };

       
            if (mesh->HasNormals()) {
                aiMatrix3x3 normalMat = aiMatrix3x3(accumulatedTransform);
                normalMat = normalMat.Inverse().Transpose();
                aiVector3D aiN = normalMat * mesh->mNormals[v];
                aiN.Normalize();
                vert.normal = { aiN.x, aiN.y, aiN.z };
            }
            else {
                vert.normal = { 0.0f, 0.0f, 0.0f };
            }

            // Tangent/bitangent
            if (mesh->HasTangentsAndBitangents()) {
                aiMatrix3x3 normalMat = aiMatrix3x3(accumulatedTransform);
                normalMat = normalMat.Inverse().Transpose();
                aiVector3D aiT = normalMat * mesh->mTangents[v];
                aiVector3D aiBT = normalMat * mesh->mBitangents[v];

                aiT.Normalize();
                aiBT.Normalize();
                vert.tangent = { aiT.x, aiT.y, aiT.z };
                vert.bitangent = { aiBT.x, aiBT.y, aiBT.z };
            }
            else {
                vert.tangent = { 0.0f, 0.0f, 0.0f };
                vert.bitangent = { 0.0f, 0.0f, 0.0f };
            }

            // UVs are not transformed by the node hierarchy
            if (mesh->mTextureCoords[0]) {
                aiVector3D aiUV = mesh->mTextureCoords[0][v];
                vert.texCoord = { aiUV.x, 1.0f - aiUV.y };
            }
            else {
                vert.texCoord = { 0.0f, 0.0f };
            }

            vertices.push_back(vert);
        }

        // 2) Extract indices
        for (unsigned int f = 0; f < mesh->mNumFaces; ++f) {
            aiFace face = mesh->mFaces[f];
            for (unsigned int j = 0; j < face.mNumIndices; ++j) {
                indices.push_back(face.mIndices[j]);
            }
        }

        // Create the Vulkan Mesh from these vertices/indices
        m_Meshes.emplace_back(m_Device, vertices, indices);

        
        Material* newMat = nullptr;
        std::string basePath = m_BaseDir;  // Path where textures live on disk
        bool isMetal = false;
       
        newMat = new Material(m_Device, m_Renderer.getTextureLayout());

        if (scenePtr->mMaterials && mesh->mMaterialIndex < scenePtr->mNumMaterials) {
            aiMaterial* aiMat = scenePtr->mMaterials[mesh->mMaterialIndex];
            aiString aiPath;

         
            auto loadOrFallback = [&](aiTextureType type, const char* fallbackFilename) -> Texture* {
                if (aiMat->GetTexture(type, 0, &aiPath) == AI_SUCCESS) {
                    std::string filename = aiPath.C_Str();
                    std::string fullPath = basePath + filename;
                    Texture* tex = new Texture(m_Device);
                    tex->loadFromFile(fullPath);
                    return tex;
                }
                else {
                    std::string fbPath = basePath + std::string(fallbackFilename);
                    Texture* tex = new Texture(m_Device);
                    tex->loadFromFile(fbPath);
                    return tex;
                }
                };

            //  Albedo (Base Color)
            Texture* albedoTex = nullptr;
			if (aiMat->GetTexture(aiTextureType_DIFFUSE, 0, &aiPath) == AI_SUCCESS) {
                std::string fname = aiPath.C_Str();
                albedoTex = new Texture(m_Device);
                albedoTex->loadFromFile(basePath + fname);
            }
            else {
                albedoTex = new Texture(m_Device);
                albedoTex->loadFromFile(basePath + "white.png");
            }

            // Normal map 
            Texture* normalTex = nullptr;
            if (aiMat->GetTexture(aiTextureType_NORMALS, 0, &aiPath) == AI_SUCCESS) {
                std::string fname = aiPath.C_Str();
                normalTex = new Texture(m_Device, VK_FORMAT_R8G8B8A8_UNORM);
                normalTex->loadFromFile(basePath + fname);
            }
            else {
                normalTex = new Texture(m_Device);
                normalTex->loadFromFile(basePath + "white.png");
            }

            // Metallic map 
            Texture* metallicTex = nullptr;
            if (aiMat->GetTexture(aiTextureType_METALNESS, 0, &aiPath) == AI_SUCCESS) {
                std::string fname = aiPath.C_Str();
                metallicTex = new Texture(m_Device);
                metallicTex->loadFromFile(basePath + fname);
            }
            else {
                metallicTex = new Texture(m_Device);
                metallicTex->loadFromFile(basePath + "white.png");
            }

            Texture* roughnessTex = nullptr;
            if (aiMat->GetTexture(aiTextureType_DIFFUSE_ROUGHNESS, 0, &aiPath) == AI_SUCCESS) {
                std::string fname = aiPath.C_Str();
                roughnessTex = new Texture(m_Device);
                roughnessTex->loadFromFile(basePath + fname);
            }
            else {
                roughnessTex = new Texture(m_Device);
                roughnessTex->loadFromFile(basePath + "white.png");
            }

            std::vector<Texture*> textures = {
                albedoTex,
				normalTex,
				metallicTex,
                roughnessTex,
            };

            newMat->setTextures(textures);
        }
        else {
            Texture* whiteTex = new Texture(m_Device);
            whiteTex->loadFromFile(basePath + "white.png");
            Texture* flatNormal = new Texture(m_Device, VK_FORMAT_R8G8B8_UNORM);

            flatNormal->loadFromFile(basePath + "white.png");
            Texture* blackTex = new Texture(m_Device);
            blackTex->loadFromFile(basePath + "white.png");

            // Albedo: white, Normal: flat, Metallic: black, Roughness: white
            std::vector<Texture*> textures = {
                whiteTex,
                flatNormal,
                blackTex,
                whiteTex
            };
            newMat->setTextures(textures);
        }

        // 5) Store the material pointer for this mesh
        m_MeshMaterials.push_back(newMat);
    }



    void Model::draw(
        VkCommandBuffer   cmd,
        VkPipelineLayout  pipelineLayout,
        SwapChain* swapchain,
        VkDescriptorSet* uboSets,
        uint32_t          currentFrame,
        bool              populateGBuffer
    ) {
        if (!populateGBuffer) {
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

            const glm::mat4& M = getModelMatrixRef();
            vkCmdPushConstants(
                cmd,
                pipelineLayout,
                VK_SHADER_STAGE_VERTEX_BIT,
                /*offset=*/ 0,
                /*size=*/   sizeof(glm::mat4),
                &M
            );

            VkExtent2D extent = swapchain->getSwapChainExtent();
            VkViewport vp{};
            vp.x = 0.0f; vp.y = 0.0f;
            vp.width = float(extent.width);
            vp.height = float(extent.height);
            vp.minDepth = 0.0f; vp.maxDepth = 1.0f;
            vkCmdSetViewport(cmd, 0, 1, &vp);

            VkRect2D sc{};
            sc.offset = { 0, 0 };
            sc.extent = extent;
            vkCmdSetScissor(cmd, 0, 1, &sc);

            for (auto& mesh : m_Meshes) {
                mesh.bind(cmd);
                mesh.draw(cmd);
            }
            return;
        }

        // Bind camera UBO at set=0 (same as before)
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

        // Push model matrix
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

        // Set viewport & scissor again
        {
            VkExtent2D extent = swapchain->getSwapChainExtent();
            VkViewport vp{};
            vp.x = 0.0f; vp.y = 0.0f;
            vp.width = float(extent.width);
            vp.height = float(extent.height);
            vp.minDepth = 0.0f; vp.maxDepth = 1.0f;
            vkCmdSetViewport(cmd, 0, 1, &vp);

            VkRect2D sc{};
            sc.offset = { 0, 0 };
            sc.extent = extent;
            vkCmdSetScissor(cmd, 0, 1, &sc);
        }

        // Loop over each mesh + bind its own material descriptor set
        for (size_t i = 0; i < m_Meshes.size(); ++i) {
            // Bind the material for this mesh (set=1)
            Material* mat = m_MeshMaterials[i];
            VkDescriptorSet matDS = mat->getDescriptorSet();
            vkCmdBindDescriptorSets(
                cmd,
                VK_PIPELINE_BIND_POINT_GRAPHICS,
                pipelineLayout,
                /*firstSet=*/ 1,
                /*descriptorSetCount=*/ 1,
                &matDS,
                0,
                nullptr
            );

            m_Meshes[i].bind(cmd);
            m_Meshes[i].draw(cmd);
        }
    }

    void Model::cleanup() {
        m_Meshes.clear();
        for (auto* mat : m_MeshMaterials) {
            delete mat;
            mat = nullptr;
        }
        m_MeshMaterials.clear();
    }

    void Model::addMaterial(Material* material) {
        m_MeshMaterials.push_back(material);
    }

    void Model::translate(const glm::vec3& delta) {
        glm::vec3 d = delta;
        m_ModelMatrix = glm::translate(glm::mat4(1.0f), d) * m_ModelMatrix;
    }

    void Model::rotate(float angleRadians, const glm::vec3& axis) {
        glm::vec3 a = glm::normalize(axis);
        m_ModelMatrix = glm::rotate(glm::mat4(1.0f), angleRadians, a) * m_ModelMatrix;
    }

    void Model::scale(const glm::vec3& factor) {
        glm::vec3 s = factor;
        m_ModelMatrix = glm::scale(glm::mat4(1.0f), s) * m_ModelMatrix;
    }

} // namespace QVR
