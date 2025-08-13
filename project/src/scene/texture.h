#pragma once
#include "image.h"
#include <stb_image.h>
#include "sampler.h"

namespace QVR
{
	namespace scene
	{
		class Texture final
		{
		public:
			Texture(VulkanContext* context,const std::string& filePath);
			~Texture();
			Texture(const Texture&) = delete;
			Texture& operator=(const Texture&) = delete;
			Texture(Texture&&) = delete;
			Texture& operator=(Texture&&) = delete;

			// Getters
			helper::Image* getImage() const { return m_image; }
			helper::Sampler* getSampler() const { return m_sampler; }

		private:
			helper::Image* m_image; // Image object for the texture
			helper::Sampler* m_sampler;

			VulkanContext* m_context{ nullptr }; // Vulkan context for resource management
		};
	}
}
