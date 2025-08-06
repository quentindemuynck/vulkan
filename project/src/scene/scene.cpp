#include "scene.h"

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