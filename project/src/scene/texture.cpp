#include "texture.h"
#include "buffer.h"
#include <filesystem>
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

namespace QVR
{
	namespace scene
	{
        Texture::Texture(VulkanContext* context,
            const std::string& filePath,
            TextureSemantic semantic,
            ChannelPack pack)
            : m_context(context)
        {
            int w, h, comp;
    bool hdr = stbi_is_hdr(filePath.c_str()) != 0;

    size_t pxCount;
    VkFormat fmt;
    VkComponentMapping swiz{ VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY,
                             VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY };

    std::vector<uint8_t> cpu8;
    std::vector<float>   cpu32;

    if (hdr) {
        float* src = stbi_loadf(filePath.c_str(), &w, &h, &comp, STBI_rgb_alpha);
        if (!src) throw std::runtime_error("failed to load hdr");

        pxCount = size_t(w) * size_t(h);
        cpu32.resize(pxCount * pack.channelCount);

        auto readf = [&](Channel c, size_t i)->float {
            switch (c) {
                case Channel::R:   return src[i + 0];
                case Channel::G:   return src[i + 1];
                case Channel::B:   return src[i + 2];
                case Channel::A:   return src[i + 3];
                case Channel::ONE: return 1.0f;
                case Channel::ZERO:return 0.0f;
            } return 0.0f;
        };

        for (size_t p = 0; p < pxCount; ++p) {
            size_t si = p * 4, di = p * pack.channelCount;
            for (uint32_t c = 0; c < pack.channelCount; ++c)
                cpu32[di + c] = readf(pack.map[c], si);
        }
        stbi_image_free(src);

        // float format (you can keep your pick logic)
        fmt = (pack.channelCount==1)? VK_FORMAT_R16_SFLOAT :
              (pack.channelCount==2)? VK_FORMAT_R16G16_SFLOAT :
              (pack.channelCount==3)? VK_FORMAT_R16G16B16_SFLOAT :
                                      VK_FORMAT_R16G16B16A16_SFLOAT;
    }
            else {
                // --- LDR 8-bit load ---
                stbi_uc* src = stbi_load(filePath.c_str(), &w, &h, &comp, STBI_rgb_alpha);
                if (!src) throw std::runtime_error("failed to load ldr");

                pxCount = static_cast<size_t>(w) * h;
                cpu8.resize(pxCount * pack.channelCount);

                auto read = [&](Channel c, size_t i)->uint8_t {
                    switch (c) {
                    case Channel::R: return src[i + 0];
                    case Channel::G: return src[i + 1];
                    case Channel::B: return src[i + 2];
                    case Channel::A: return src[i + 3];
                    case Channel::ONE: return 255;
                    case Channel::ZERO: return 0;
                    }
                    return 0;
                    };

                for (size_t p = 0; p < pxCount; ++p) {
                    size_t si = p * 4;
                    size_t di = p * pack.channelCount;
                    for (uint32_t c = 0; c < pack.channelCount; ++c)
                        cpu8[di + c] = read(pack.map[c], si);
                }
                stbi_image_free(src);

                // Pick UNORM format
                ColorSpace cs = spaceFor(semantic);
                fmt = pickFormat(pack.channelCount, cs);
            }

            // swizzle adjustment
            if (pack.channelCount == 1) {
                swiz = { VK_COMPONENT_SWIZZLE_R, VK_COMPONENT_SWIZZLE_R,
                         VK_COMPONENT_SWIZZLE_R, VK_COMPONENT_SWIZZLE_ONE };
            }
            else if (pack.channelCount == 2) {
                swiz = { VK_COMPONENT_SWIZZLE_R, VK_COMPONENT_SWIZZLE_R,
                         VK_COMPONENT_SWIZZLE_R, VK_COMPONENT_SWIZZLE_G };
            }

            // --- staging + upload ---
            VkDeviceSize byteSize = hdr
                ? sizeof(float) * cpu32.size()
                : sizeof(uint8_t) * cpu8.size();

            helper::Buffer staging(byteSize,
                VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                VMA_MEMORY_USAGE_CPU_ONLY,
                m_context->getDeviceAllocator());
            staging.upload(hdr ? (void*)cpu32.data() : (void*)cpu8.data(), byteSize);

            m_sampler = new helper::Sampler(m_context);

    
        	m_image = new helper::Image(
                     m_context,
                     helper::ImageType::Color,
                     helper::ImageUsageFlags::Sampled | helper::ImageUsageFlags::TransferDestination,
                     glm::vec2(w, h),
                     hdr,
                     fmt,
                     swiz);


            

            m_image->transitionImageLayout(VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            m_image->copyFromBuffer(&staging);
            m_image->transitionImageLayout(VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
            m_image->createView();

            staging.destroy();

            m_isHDR = hdr;
            m_width = w;
            m_height = h;
            // Prefer an explicit semantic, fall back to the common 2:1 heuristic:
            m_isEquirect =  (w == 2 * h);

        }


		Texture::Texture(VulkanContext* context, uint8_t r, uint8_t g, uint8_t b, uint8_t a, TextureSemantic semantic, ChannelPack pack)
			: m_context(context)
		{
            const int texWidth = 1;
            const int texHeight = 1;

            // Original RGBA pixel
            uint8_t srcPixel[4] = { r, g, b, a };

            // Repack according to ChannelPack
            std::vector<uint8_t> cpu;
            cpu.resize(pack.channelCount);

            auto readChannel = [&](Channel c)->uint8_t {
                switch (c) {
                case Channel::R:    return srcPixel[0];
                case Channel::G:    return srcPixel[1];
                case Channel::B:    return srcPixel[2];
                case Channel::A:    return srcPixel[3];
                case Channel::ONE:  return 255;
                case Channel::ZERO: return 0;
                }
                return 0;
                };

            for (uint32_t i = 0; i < pack.channelCount; ++i) {
                cpu[i] = readChannel(pack.map[i]);
            }

            // Pick format based on semantic (sRGB vs Linear) and channel count
            ColorSpace cs = spaceFor(semantic);
            VkFormat fmt = pickFormat(pack.channelCount, cs);

            // Decide swizzle so shaders can still sample vec4 if needed
            VkComponentMapping swiz{
                VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY,
                VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY
            };
            if (pack.channelCount == 1) {
                swiz = { VK_COMPONENT_SWIZZLE_R, VK_COMPONENT_SWIZZLE_R,
                         VK_COMPONENT_SWIZZLE_R, VK_COMPONENT_SWIZZLE_ONE };
            }
            else if (pack.channelCount == 2) {
                swiz = { VK_COMPONENT_SWIZZLE_R, VK_COMPONENT_SWIZZLE_R,
                         VK_COMPONENT_SWIZZLE_R, VK_COMPONENT_SWIZZLE_G };
            }

           
            helper::Buffer staging(cpu.size(),
                VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                VMA_MEMORY_USAGE_CPU_ONLY,
                m_context->getDeviceAllocator());
            staging.upload(cpu.data(), cpu.size());

            m_sampler = new helper::Sampler(m_context);

            m_image = new helper::Image(
                m_context,
                helper::ImageType::Color,
                helper::ImageUsageFlags::Sampled | helper::ImageUsageFlags::TransferDestination,
                glm::vec2(texWidth, texHeight),
                false,            
                fmt,              
                swiz              
            );

            m_image->transitionImageLayout(VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            m_image->copyFromBuffer(&staging);
            m_image->transitionImageLayout(VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
            m_image->createView();

            staging.destroy();

		}

		Texture::~Texture()
		{

            delete m_image;
            m_image = nullptr;


            delete m_sampler;
            m_sampler = nullptr;
		}
	}
}