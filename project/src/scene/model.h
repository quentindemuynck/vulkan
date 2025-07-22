#pragma once
#include <vector>
#include "structs.h"

namespace QVR
{
	namespace scene
	{
		class Model final
		{
		public:
			Model() = default;
			~Model() = default;
			// Disable copy and move semantics
			Model(const Model&) = delete;
			Model& operator=(const Model&) = delete;
			Model(Model&&) = delete;
			Model& operator=(Model&&) = delete;
			// Add model properties and methods here

		private:

			const std::vector<util::Vertex> m_vertices = 
			{
				{{0.0f, -0.5f}, {1.0f, 0.0f, 0.0f}},
				{{0.5f, 0.5f}, {0.0f, 1.0f, 0.0f}},
				{{-0.5f, 0.5f}, {0.0f, 0.0f, 1.0f}}
			};
		};
	}
}
