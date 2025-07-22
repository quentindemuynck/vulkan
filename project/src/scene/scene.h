#pragma once

namespace QVR
{
	namespace scene
	{
		class Scene final
		{
		public:
			Scene() = default;
			~Scene() = default;
			// Disable copy and move semantics
			Scene(const Scene&) = delete;
			Scene& operator=(const Scene&) = delete;
			Scene(Scene&&) = delete;
			Scene& operator=(Scene&&) = delete;
			// Add scene properties and methods here
		};
	}
}