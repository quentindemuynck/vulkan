#pragma once

namespace QVR
{
	namespace scene
	{
		class Material
		{
		public:
			Material() = default;
			~Material() = default;
			// Disable copy and move semantics
			Material(const Material&) = delete;
			Material& operator=(const Material&) = delete;
			Material(Material&&) = delete;
			Material& operator=(Material&&) = delete;
			// Add material properties and methods here
		};

	}
}