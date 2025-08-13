#include "texture.h"
#include "buffer.h"
#include <filesystem>
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

namespace QVR
{
	namespace scene
	{
		Texture::Texture(VulkanContext* context, const std::string& filePath)
			: m_context(context)
		{
			int texWidth, texHeight, texChannels;
			stbi_uc* pixels = stbi_load(filePath.c_str(), &texWidth, &texHeight, &texChannels, STBI_rgb_alpha);
			VkDeviceSize imageSize = texWidth * texHeight * 4;

			std::cout << "Current working directory: "
				<< std::filesystem::current_path() << std::endl;

			std::cout << "Attempting to load texture from: " << filePath << std::endl;

			if (!std::filesystem::exists(filePath)) {
				std::cerr << "File does not exist at path: " << filePath << std::endl;
			}
			else {
				std::cout << "File found, proceeding with stbi_load..." << std::endl;
			}

			if (!pixels) {
				const char* reason = stbi_failure_reason();
				std::cerr << "stbi_load failed: " << (reason ? reason : "<no reason>") << std::endl;
				throw std::runtime_error("failed to load texture image!");
			}

			helper::Buffer stagingBuffer(imageSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_MEMORY_USAGE_CPU_ONLY, m_context->getDeviceAllocator());

			stagingBuffer.upload(pixels, imageSize);
			stbi_image_free(pixels);

			// Change type later!!!!!!!!!
			m_image = new helper::Image(m_context, helper::ImageType::Color, helper::ImageUsageFlags::Sampled | helper::ImageUsageFlags::TransferDestination, glm::vec2(texWidth, texHeight), false);
			m_image->transitionImageLayout(VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
			m_image->copyFromBuffer(&stagingBuffer);
			m_image->transitionImageLayout(VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
			m_image->createView();

			m_sampler = new helper::Sampler(m_context);

			stagingBuffer.destroy();
		}

		Texture::~Texture()
		{
			delete m_image; 
			m_image = nullptr;

			if (m_sampler)
			{
				delete m_sampler;
				m_sampler = nullptr;
			}
		}
	}
}