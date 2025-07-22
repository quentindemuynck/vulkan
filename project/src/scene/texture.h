#pragma once

namespace QVR
{
	namespace scene
	{
		class Texture final
		{
		public:
			Texture() = default;
			~Texture() = default;
			// Disable copy and move semantics
			Texture(const Texture&) = delete;
			Texture& operator=(const Texture&) = delete;
			Texture(Texture&&) = delete;
			Texture& operator=(Texture&&) = delete;
			// Add texture properties and methods here
		};
	}
}