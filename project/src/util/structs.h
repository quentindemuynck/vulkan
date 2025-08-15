#pragma once
#include <array>
#include <functional>
#include <vulkan/vulkan_core.h>

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/hash.hpp>
#include "glm/fwd.hpp"
#include "glm/vec2.hpp"
#include "glm/vec3.hpp"
#include "glm/mat4x4.hpp"

namespace QVR
{
	namespace util
	{

        struct Vertex
		{
            glm::vec3 pos;
            glm::vec3 normal;
			glm::vec3 tangent;
			glm::vec2 texCoord;

			static VkVertexInputBindingDescription getBindingDescription()
			{
                VkVertexInputBindingDescription bindingDescription{};

                bindingDescription.stride = sizeof(Vertex);
                bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

                return bindingDescription;
			}

            static std::array<VkVertexInputAttributeDescription, 4> getAttributeDescriptions()
        	{
                std::array<VkVertexInputAttributeDescription, 4> attributeDescriptions{};

                attributeDescriptions[0].binding = 0;
                attributeDescriptions[0].location = 0;
                attributeDescriptions[0].format = VK_FORMAT_R32G32B32_SFLOAT;
                attributeDescriptions[0].offset = offsetof(Vertex, pos);

                attributeDescriptions[1].binding = 0;
                attributeDescriptions[1].location = 1;
                attributeDescriptions[1].format = VK_FORMAT_R32G32B32_SFLOAT;
                attributeDescriptions[1].offset = offsetof(Vertex, normal);

                attributeDescriptions[2].binding = 0;
                attributeDescriptions[2].location = 2;
                attributeDescriptions[2].format = VK_FORMAT_R32G32B32_SFLOAT;
                attributeDescriptions[2].offset = offsetof(Vertex, tangent);

                attributeDescriptions[3].binding = 0;
                attributeDescriptions[3].location = 3;
                attributeDescriptions[3].format = VK_FORMAT_R32G32_SFLOAT;
                attributeDescriptions[3].offset = offsetof(Vertex, texCoord);

                return attributeDescriptions;
            }

            bool operator==(const Vertex& other) const
        	{
                return pos == other.pos && normal == other.normal && texCoord == other.texCoord && tangent == other.tangent;
            }
        };


        struct MVP
        {
            glm::mat4 model{ 1.0f };
            glm::mat4 view{ 1.0f };
            glm::mat4 projection{ 1.0f };
        };

        struct VulkanLimits
		{
            VkDeviceSize minUBOOffsetAlign = 1;
            VkDeviceSize minSSBOOffsetAlign = 1;
			float maxAnisotropy = 1.0f;
        };

        struct DeletionQueue
		{

            void push(std::function<void()>&& fn)
        	{
                functions.push_back(std::move(fn));
            }

            // cleanup in reverse order
            void flush()
        	{
                for (auto it = functions.rbegin(); it != functions.rend(); ++it) 
                {
                    (*it)();
                }
                functions.clear();
            }

        private:
            std::vector<std::function<void()>> functions;
        };
	}
}

namespace std
{
    template<> struct hash<QVR::util::Vertex>
	{
        size_t operator()(QVR::util::Vertex const& vertex) const
    	{
            return ((hash<glm::vec3>()(vertex.pos) ^
                (hash<glm::vec3>()(vertex.normal) << 1)) >> 1) ^
                (hash<glm::vec2>()(vertex.texCoord) << 1);
        }
    };
}
