#pragma once
#include "image.h"
#include <stb_image.h>
#include "sampler.h"

namespace QVR
{
	namespace scene
	{
		enum class Channel { R, G, B, A, ONE, ZERO };
		enum class ColorSpace { UNORM, SRGB, SFLOAT };

		struct ChannelPack
		{
			uint32_t channelCount = 4;
			Channel map[4] = { Channel::R, Channel::G, Channel::B, Channel::A };

			static ChannelPack KeepRGBA() {
				return { 4, { Channel::R, Channel::G, Channel::B, Channel::A } };
			}
			static ChannelPack RFrom(Channel src) {
				return { 1, { src, Channel::ZERO, Channel::ZERO, Channel::ZERO } };
			}
			static ChannelPack RGFrom(Channel s0, Channel s1) {
				return { 2, { s0, s1, Channel::ZERO, Channel::ZERO } };
			}
			static ChannelPack RGBFrom(Channel s0, Channel s1, Channel s2) {
				return { 3, { s0, s1, s2, Channel::ZERO } };
			}
			static ChannelPack RGBAFrom(Channel s0, Channel s1, Channel s2, Channel s3) {
				return { 4, { s0, s1, s2, s3 } };
			}
		};


		enum class TextureSemantic
		{
			Albedo,      
			Normal,     
			Roughness,   
			Metallic,
			Specular,
			IBL,
		};

		static ColorSpace spaceFor(TextureSemantic s)
		{
			switch (s) {
			case TextureSemantic::Normal: return ColorSpace::UNORM;
			case TextureSemantic::IBL: return ColorSpace::SFLOAT;
			default:                        return ColorSpace::SRGB; 
			}
		}

		static VkFormat pickFormat(uint32_t channels, ColorSpace cs)
		{
			switch (cs)
			{
			case ColorSpace::SRGB:
				switch (channels) {
				case 1:  return VK_FORMAT_R8_SRGB;            
				case 2:  return VK_FORMAT_R8G8_SRGB;          
				case 3:  return VK_FORMAT_R8G8B8_SRGB;
				case 4:  return VK_FORMAT_R8G8B8A8_SRGB;
				default: return VK_FORMAT_R8G8B8A8_SRGB;
				}

			case ColorSpace::UNORM:
				switch (channels) {
				case 1:  return VK_FORMAT_R8_UNORM;
				case 2:  return VK_FORMAT_R8G8_UNORM;
				case 3:  return VK_FORMAT_R8G8B8_UNORM;
				case 4:  return VK_FORMAT_R8G8B8A8_UNORM;
				default: return VK_FORMAT_R8G8B8A8_UNORM;
				}

			case ColorSpace::SFLOAT:
				switch (channels)
				{
				case 1:  return VK_FORMAT_R32_SFLOAT;
				case 2:  return VK_FORMAT_R32G32_SFLOAT;
				case 3:  return VK_FORMAT_R32G32B32_SFLOAT;     
				case 4:  return VK_FORMAT_R32G32B32A32_SFLOAT;
				default: return VK_FORMAT_R32G32B32A32_SFLOAT;
				}
			}
			// Fallback
			return VK_FORMAT_R8G8B8A8_UNORM;
		}

		class Texture final
		{
		public:
			Texture(VulkanContext* context,const std::string& filePath,TextureSemantic semantic , ChannelPack pack = ChannelPack::KeepRGBA());
			Texture(VulkanContext* context, uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255, TextureSemantic semantic = TextureSemantic::Albedo, ChannelPack pack = ChannelPack::KeepRGBA());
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
			bool m_isHDR;
			float m_width;
			float m_height;
	
			bool m_isEquirect;
		};
	}
}
