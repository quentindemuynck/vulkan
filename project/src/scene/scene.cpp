#include "scene.h"

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <filesystem>

#include <glm/glm.hpp>
#include <glm/gtx/matrix_decompose.hpp>
#include <glm/gtx/quaternion.hpp>


namespace
{

	static glm::mat4 aiToGlm(const aiMatrix4x4& m) {
		glm::mat4 r(1.0f);
		r[0][0] = m.a1; r[1][0] = m.a2; r[2][0] = m.a3; r[3][0] = m.a4;
		r[0][1] = m.b1; r[1][1] = m.b2; r[2][1] = m.b3; r[3][1] = m.b4;
		r[0][2] = m.c1; r[1][2] = m.c2; r[2][2] = m.c3; r[3][2] = m.c4;
		r[0][3] = m.d1; r[1][3] = m.d2; r[2][3] = m.d3; r[3][3] = m.d4;
		return r;
	}


	static std::string getAlbedoTexturePath(aiMaterial* mat) {
		aiString tex;
		if (mat->GetTextureCount(aiTextureType_BASE_COLOR) > 0 &&
			mat->GetTexture(aiTextureType_BASE_COLOR, 0, &tex) == AI_SUCCESS) {
			return tex.C_Str();
		}
		if (mat->GetTextureCount(aiTextureType_DIFFUSE) > 0 &&
			mat->GetTexture(aiTextureType_DIFFUSE, 0, &tex) == AI_SUCCESS) {
			return tex.C_Str();
		}
		return {};
	}

}

namespace QVR
{
	namespace scene
	{
		Scene::Scene(std::vector<scene::Model*> models)
			: m_models(models)
		{
			if (m_models.empty())
			{
				throw std::runtime_error("Scene initialized with an empty model list.");
			}
        
		}

		Scene::Scene(VulkanContext* context, const std::string& filePath, std::vector<Material*>& materials, std::vector<Texture*>& textureVector)
		{
			loadFromFile(context, filePath, materials, textureVector);
		}

        Scene::~Scene()
        {
            for (auto& model : m_models) { delete model; }
            m_models.clear();

            if (m_lightCountBuffer) {       delete m_lightCountBuffer;       m_lightCountBuffer = nullptr; }
            if (m_directionalLightBuffer) {  delete m_directionalLightBuffer; m_directionalLightBuffer = nullptr; }
            if (m_pointLightsBuffer) {  delete m_pointLightsBuffer;      m_pointLightsBuffer = nullptr; }
        }

        void Scene::fillGpuLightBuffer(VulkanContext* context)
        {
            //
            m_gpuLightBufferData.pointLights.clear();
            m_gpuLightBufferData.directionLights.clear();

            for (const auto& pl : m_pointLights)
                m_gpuLightBufferData.pointLights.push_back(pl.gpu());

            for (const auto& dl : m_directionalLights)
            {
                m_gpuLightBufferData.directionLights.push_back(dl.gpu());
            }

            // counts header
            m_gpuLightBufferData.header.pointCount = static_cast<uint32_t>(m_gpuLightBufferData.pointLights.size());
            m_gpuLightBufferData.header.dirCount = static_cast<uint32_t>(m_gpuLightBufferData.directionLights.size());

            const size_t dirBytes = m_gpuLightBufferData.directionLights.size() * sizeof(DirectionalLightGPU);
            const size_t pointBytes = m_gpuLightBufferData.pointLights.size() * sizeof(PointLightGPU);
            const size_t countBytes = sizeof(LightHeaderGPU);


            // Small helpers
            auto ensureSize = [&](helper::Buffer*& buf, size_t bytes, VkBufferUsageFlags usage)
                {
                    size_t allocBytes = bytes > 0 ? bytes : 1; // Vulkan: size must be > 0
                    if (!buf || allocBytes > buf->getSize())
                    {
                        if (buf) { buf->destroy(); delete buf; buf = nullptr; }
                        buf = new helper::Buffer(
                            allocBytes,
                            usage | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                            VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE,
                            context->getDeviceAllocator()
                        );
                    }
                };

            auto upload = [&](helper::Buffer* dst, const void* src, size_t bytes)
                {
                    if (bytes == 0) return; // nothing to upload
                    helper::Buffer staging(
                        bytes,
                        VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                        VMA_MEMORY_USAGE_CPU_ONLY,
                        context->getDeviceAllocator()
                    );
                    staging.upload(src, bytes);
                    dst->copyData(&staging, bytes, *context->getCommandPool(), *context->getLogicalDeviceManager());
                    staging.destroy();
                };

            // Ensure buffers exist / are large enough
            ensureSize(m_lightCountBuffer, countBytes, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT);  
            ensureSize(m_directionalLightBuffer, dirBytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
            ensureSize(m_pointLightsBuffer, pointBytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);

            // Upload data
            upload(m_lightCountBuffer, &m_gpuLightBufferData.header, countBytes);
            if (dirBytes)   upload(m_directionalLightBuffer, m_gpuLightBufferData.directionLights.data(), dirBytes);
            if (pointBytes) upload(m_pointLightsBuffer, m_gpuLightBufferData.pointLights.data(), pointBytes);

            context->getDeletionQueue().push([=]() {
                m_lightCountBuffer->destroy();
                m_directionalLightBuffer->destroy();
                m_pointLightsBuffer->destroy();
                });

        }

        void Scene::updateGpuBuffers_NoResize(VulkanContext* context)
        {
            // rebuild CPU-side light data if your CPU structs changed
            m_gpuLightBufferData.pointLights.clear();
            m_gpuLightBufferData.directionLights.clear();

            for (const auto& pl : m_pointLights)        m_gpuLightBufferData.pointLights.push_back(pl.gpu());
            for (const auto& dl : m_directionalLights)  m_gpuLightBufferData.directionLights.push_back(dl.gpu());

            m_gpuLightBufferData.header.pointCount = static_cast<uint32_t>(m_gpuLightBufferData.pointLights.size());
            m_gpuLightBufferData.header.dirCount = static_cast<uint32_t>(m_gpuLightBufferData.directionLights.size());

            const size_t dirBytes = m_gpuLightBufferData.directionLights.size() * sizeof(DirectionalLightGPU);
            const size_t pointBytes = m_gpuLightBufferData.pointLights.size() * sizeof(PointLightGPU);
            const size_t countBytes = sizeof(LightHeaderGPU);

            auto upload = [&](helper::Buffer* dst, const void* src, size_t bytes)
                {
                    if (!dst || bytes == 0) return;
                    // WARNING: no size checks by design (must be large enough already)
                    helper::Buffer staging(
                        bytes,
                        VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                        VMA_MEMORY_USAGE_CPU_ONLY,
                        context->getDeviceAllocator()
                    );
                    staging.upload(src, bytes);
                    dst->copyData(&staging, bytes, *context->getCommandPool(), *context->getLogicalDeviceManager());
                    staging.destroy();
                };

            // lights
            if (m_lightCountBuffer)       upload(m_lightCountBuffer, &m_gpuLightBufferData.header, countBytes);
            if (m_directionalLightBuffer) upload(m_directionalLightBuffer, m_gpuLightBufferData.directionLights.data(), dirBytes);
            if (m_pointLightsBuffer)      upload(m_pointLightsBuffer, m_gpuLightBufferData.pointLights.data(), pointBytes);
        }


        void Scene::calculateAABBB()
        {
            m_sceneAABB.min = { FLT_MAX,  FLT_MAX,  FLT_MAX };
            m_sceneAABB.max = { -FLT_MAX, -FLT_MAX, -FLT_MAX };

            if (m_models.empty()) return;

            for (const auto& model : m_models)
            {
                const glm::mat4 M = model->getModelMatrix();


                std::vector<glm::vec3> vertices;
                for (auto vert : model->getVertices())
                {
                    vertices.push_back(vert.pos);
                }

                const AABB local = computeLocalAABBFromVertices(vertices);

                // Transform the 8 corners
                glm::vec3 corners[8];
                getAABBCorners(local, corners);

                for (int i = 0; i < 8; ++i)
                {
                    const glm::vec4 wp = M * glm::vec4(corners[i], 1.0f);
                    m_sceneAABB.expand(glm::vec3(wp));
                }
            }
        }

        AABB Scene::getAABB()
        {
            return m_sceneAABB;
        }

        void Scene::loadFromFile(VulkanContext* context,
                                 const std::string& filePath,
                                 std::vector<Material*>& materials,
                                 std::vector<Texture*>& textureVector)
        {
            Assimp::Importer importer;
            const aiScene* aiscene = importer.ReadFile(
                filePath.c_str(),
                aiProcess_Triangulate |
                aiProcess_GenSmoothNormals |
                aiProcess_JoinIdenticalVertices |
                aiProcess_ImproveCacheLocality |
                aiProcess_SortByPType |
                aiProcess_FlipUVs |
                aiProcess_CalcTangentSpace
            );

            if (!aiscene || (aiscene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !aiscene->mRootNode) {
                throw std::runtime_error(std::string("Assimp failed: ") + importer.GetErrorString());
            }

            const std::filesystem::path baseDir = std::filesystem::path(filePath).parent_path();

            // Cache materials by Assimp material index so we reuse Material* across meshes.
            std::unordered_map<unsigned, Material*> materialCache;
            materialCache.reserve(aiscene->mNumMaterials);

            auto firstTexPath = [](aiMaterial* m, aiTextureType type) -> std::string {
                if (!m) return {};
                if (m->GetTextureCount(type) > 0) {
                    aiString s;
                    if (m->GetTexture(type, 0, &s) == AI_SUCCESS) return std::string(s.C_Str());
                }
                return {};
                };

            auto loadIfFileBacked = [&](const std::string& rel) -> std::optional<std::filesystem::path> {
                if (rel.empty() || rel[0] == '*') return std::nullopt; // ignore embedded for now
                return baseDir / std::filesystem::path(rel);
                };

            // Builds a new Material (with fresh Texture objects) for a given aiMaterial.
            auto buildMaterial = [&](aiMaterial* aimat) -> Material* {
                Material* mat = new Material(context);

                // Albedo
                {
                    std::string rel = firstTexPath(aimat, aiTextureType_BASE_COLOR);
                    if (rel.empty()) rel = firstTexPath(aimat, aiTextureType_DIFFUSE);
                    if (auto full = loadIfFileBacked(rel)) {
                        Texture* t = new Texture(context, full->string(), TextureSemantic::Albedo);
                        mat->setDiffuseTexture(t);
                        textureVector.push_back(t);
                    }
                }
                // Normal
                {
                    std::string rel = firstTexPath(aimat, aiTextureType_NORMALS);
                    if (auto full = loadIfFileBacked(rel)) {
                        Texture* t = new Texture(context, full->string(), TextureSemantic::Normal);
                        mat->setNormalTexture(t);
                        textureVector.push_back(t);
                    }
                }
                // Roughness  (keep its own Texture instance even if path == metallic)
                {
                    std::string rel = firstTexPath(aimat, aiTextureType_DIFFUSE_ROUGHNESS);
                    if (rel.empty()) rel = firstTexPath(aimat, aiTextureType_SHININESS); // sometimes abused
                    if (auto full = loadIfFileBacked(rel)) {
                        Texture* t = new Texture(
                            context, full->string(), TextureSemantic::Roughness,
                            ChannelPack::RGBAFrom(Channel::G, Channel::G, Channel::G, Channel::A)
                        );
                        mat->setRoughnessTexture(t);
                        textureVector.push_back(t);
                    }
                }
                // Metallic  (separate Texture instance; different packing)
                {
                    std::string rel = firstTexPath(aimat, aiTextureType_METALNESS);
                    if (auto full = loadIfFileBacked(rel)) {
                        Texture* t = new Texture(
                            context, full->string(), TextureSemantic::Metallic,
                            ChannelPack::RGBAFrom(Channel::B, Channel::B, Channel::B, Channel::A)
                        );
                        mat->setMetallicTexture(t);
                        textureVector.push_back(t);
                    }
                }

                materials.push_back(mat); // app owns lifetime
                return mat;
                };

            std::function<void(aiNode*, const glm::mat4&)> processNode =
                [&](aiNode* node, const glm::mat4& parentXf)
                {
                    glm::mat4 local = aiToGlm(node->mTransformation);
                    glm::mat4 world = parentXf * local;

                    for (unsigned i = 0; i < node->mNumMeshes; ++i) {
                        aiMesh* mesh = aiscene->mMeshes[node->mMeshes[i]];

                        std::vector<util::Vertex> vertices;
                        std::vector<uint32_t> indices;
                        vertices.reserve(mesh->mNumVertices);
                        indices.reserve(mesh->mNumFaces * 3);

                        for (unsigned v = 0; v < mesh->mNumVertices; ++v) {
                            util::Vertex vert{};
                            vert.pos = {
                                mesh->mVertices[v].x,
                                mesh->mVertices[v].y,
                                mesh->mVertices[v].z
                            };

                            if (mesh->mTextureCoords[0]) {
                                vert.texCoord = {
                                    mesh->mTextureCoords[0][v].x,
                                    mesh->mTextureCoords[0][v].y
                                };
                            }
                            else {
                                vert.texCoord = { 0.0f, 0.0f };
                            }

                            if (mesh->HasNormals()) {
                                vert.normal = {
                                    mesh->mNormals[v].x,
                                    mesh->mNormals[v].y,
                                    mesh->mNormals[v].z
                                };
                            }
                            else {
                                vert.normal = { 0.0f, 0.0f, 1.0f }; // fallback
                            }

                            if (mesh->HasTangentsAndBitangents()) {
                                vert.tangent = {
                                    mesh->mTangents[v].x,
                                    mesh->mTangents[v].y,
                                    mesh->mTangents[v].z
                                };
                            }
                            else {
                                vert.tangent = { 1.0f, 0.0f, 0.0f }; // fallback
                            }

                            vertices.push_back(vert);
                        }

                        for (unsigned f = 0; f < mesh->mNumFaces; ++f) {
                            const aiFace& face = mesh->mFaces[f];
                            if (face.mNumIndices == 3) {
                                indices.push_back(face.mIndices[0]);
                                indices.push_back(face.mIndices[1]);
                                indices.push_back(face.mIndices[2]);
                            }
                        }

                        Model* model = new Model(context, vertices, indices);

                        // Decompose world matrix
                        glm::vec3 skew, translation, scale;
                        glm::vec4 perspective;
                        glm::quat orientation;
                        glm::decompose(world, scale, orientation, translation, skew, perspective);

                        glm::vec3 eulerDeg = glm::degrees(glm::eulerAngles(orientation));

                        model->setPosition(translation);
                        model->setRotation(eulerDeg);
                        model->setScale(scale);

                        // Reuse Material by material index; do NOT reuse Texture objects across materials.
                        Material* mat = nullptr;
                        if (mesh->mMaterialIndex < aiscene->mNumMaterials && aiscene->mMaterials) {
                            auto it = materialCache.find(mesh->mMaterialIndex);
                            if (it != materialCache.end()) {
                                mat = it->second;
                            }
                            else {
                                aiMaterial* aimat = aiscene->mMaterials[mesh->mMaterialIndex];
                                mat = buildMaterial(aimat);
                                materialCache.emplace(mesh->mMaterialIndex, mat);
                            }
                        }
                        else {
                            // 
                            constexpr unsigned kNoMatKey = std::numeric_limits<unsigned>::max();
                            auto it = materialCache.find(kNoMatKey);
                            if (it != materialCache.end()) {
                                mat = it->second;
                            }
                            else {
                                mat = new Material(context);
                                materials.push_back(mat);
                                materialCache.emplace(kNoMatKey, mat);
                            }
                        }

                        model->setMaterial(mat);
                        m_models.push_back(model);
                    }

                    for (unsigned c = 0; c < node->mNumChildren; ++c) {
                        processNode(node->mChildren[c], world);
                    }
                };

            const glm::mat4 yUpToZUp = glm::rotate(glm::mat4(1.0f),
                glm::radians(90.0f),
                glm::vec3(1, 0, 0));

            processNode(aiscene->mRootNode, yUpToZUp);
        }

        AABB Scene::computeLocalAABBFromVertices(const std::vector<glm::vec3>& verts)
        {
            AABB a;
            for (const auto& v : verts) a.expand(v);
            return a;
        }


        void Scene::addModel(scene::Model* model)
		{
			if (model)
			{
				m_models.push_back(model);
			}
			else
			{
				throw std::runtime_error("Cannot add a null model to the scene.");
			}
		}

		void Scene::removeModel(scene::Model* model)
		{
			auto it = std::find(m_models.begin(), m_models.end(), model);
			if (it != m_models.end())
			{
				m_models.erase(it);
			}
		}

        void Scene::addDirectionalLight(DirectionalLight light)
        {
            m_directionalLights.push_back(light);
        }

		void Scene::addPointLight(PointLight light)
		{
			m_pointLights.push_back(light);
		}

		
	}
}