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

		Scene::Scene(VulkanContext* context, const std::string& filePath)
		{
			loadFromFile(context, filePath);

		}

		Scene::~Scene()
		{
			for (auto& model : m_models)
			{
				if (model)
				{
					delete model;
					model = nullptr;
				}
			}
			m_models.clear();
		}

        void Scene::loadFromFile(VulkanContext* context, const std::string& filePath)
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
                                vert.normal =
                                {
                                    mesh->mNormals[v].x,
                                    mesh->mNormals[v].y,
                                    mesh->mNormals[v].z
                                };
                            }
                            else 
                            {
                                vert.normal = { 0.0f, 0.0f, 1.0f }; // fallback
                            }

							if (mesh->HasTangentsAndBitangents())
                            {
								vert.tangent =
                                {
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

                        // Material
                        Material* mat = new Material(context);
                        if (mesh->mMaterialIndex < aiscene->mNumMaterials && aiscene->mMaterials)
                        {
                            aiMaterial* aimat = aiscene->mMaterials[mesh->mMaterialIndex];

                            auto firstTexPath = [&](aiMaterial* m, aiTextureType type) -> std::string
                                {
                                    if (m->GetTextureCount(type) > 0)
                                    {
                                        aiString s;
                                        if (m->GetTexture(type, 0, &s) == AI_SUCCESS) return std::string(s.C_Str());
                                    }
                                    return {};
                                };

                            auto loadIfFileBacked = [&](const std::string& rel) -> std::optional<std::filesystem::path>
                                {
                                    if (rel.empty() || rel[0] == '*') return std::nullopt; // ignore embedded for now
                                    return baseDir / std::filesystem::path(rel);
                                };

                            // Albedo
                            {
                                std::string rel = firstTexPath(aimat, aiTextureType_BASE_COLOR);
                                if (rel.empty()) rel = firstTexPath(aimat, aiTextureType_DIFFUSE);
                                if (auto full = loadIfFileBacked(rel))
                                {
                                    Texture* t = new Texture(context, full->string(), TextureSemantic::Albedo);
                                    mat->setDiffuseTexture(t);
                                }
                            }

                            // Normal
                            {
                                std::string rel = firstTexPath(aimat, aiTextureType_NORMALS);
                                if (auto full = loadIfFileBacked(rel))
                                {
                                    Texture* t = new Texture(context, full->string(), TextureSemantic::Normal);
                                    mat->setNormalTexture(t);
                                }
                            }

                            // Roughness
                            {
                                std::string rel = firstTexPath(aimat, aiTextureType_DIFFUSE_ROUGHNESS);
                                if (rel.empty()) rel = firstTexPath(aimat, aiTextureType_SHININESS); // sometimes abused for roughness
                                if (auto full = loadIfFileBacked(rel))
                                {
                                    Texture* t = new Texture(
                                        context, full->string(), TextureSemantic::Roughness,
                                        ChannelPack::RGBAFrom(Channel::G, Channel::G, Channel::G, Channel::A)
                                    );
                                    mat->setRoughnessTexture(t);
                                }
                            }

                            // Metallic
                            {
                                std::string rel = firstTexPath(aimat, aiTextureType_METALNESS);
                                if (auto full = loadIfFileBacked(rel))
                                {
                                    Texture* t = new Texture(
                                        context, full->string(), TextureSemantic::Metallic,
                                        ChannelPack::RGBAFrom(Channel::B, Channel::B, Channel::B, Channel::A)
                                    );
                                    mat->setMetallicTexture(t);
                                }
                            }
                        }

                        model->setMaterial(mat);
                        m_models.push_back(model);
                    }

                    for (unsigned c = 0; c < node->mNumChildren; ++c)
                    {
                        processNode(node->mChildren[c], world);
                    }
                };

            const glm::mat4 yUpToZUp = glm::rotate(glm::mat4(1.0f),
                glm::radians(90.0f),
                glm::vec3(1, 0, 0));

            processNode(aiscene->mRootNode, yUpToZUp);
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
	}
}