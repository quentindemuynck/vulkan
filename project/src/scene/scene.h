#pragma once
#include "model.h"

namespace QVR
{
	namespace scene
	{
		class Scene final
		{
		public:
			Scene(std::vector<scene::Model*> models);
			Scene() = default; // Default constructor

			~Scene() = default;
			// Disable copy and move semantics
			Scene(const Scene&) = delete;
			Scene& operator=(const Scene&) = delete;
			Scene(Scene&&) = delete;
			Scene& operator=(Scene&&) = delete;
			void addModel(scene::Model* model);
			void removeModel(scene::Model* model);
			const std::vector<scene::Model*>& getModels() const { return m_models; }
			void clearModels() { m_models.clear(); }

		private:
			std::vector<scene::Model*> m_models; // List of models in the scene
		};
	}
}
