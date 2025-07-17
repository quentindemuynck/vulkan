#pragma once
#include <vulkan/vulkan_core.h>
#include "structs.h"

namespace QVR
{
	class RenderPass final
	{
	public:
		RenderPass(util::DeletionQueue& deletionQueue,
            VkDevice device,
            VkFormat colorFormat,
            VkFormat depthFormat = VK_FORMAT_UNDEFINED,
            VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT);

        ~RenderPass();

        // non-copyable
        RenderPass(const RenderPass&) = delete;
        RenderPass& operator=(const RenderPass&) = delete;

        RenderPass(RenderPass&& other) = delete;
        RenderPass& operator=(RenderPass&& other) = delete;

        VkRenderPass get() const noexcept { return m_renderPass; }
	private:
		util::DeletionQueue& m_deletionQueue; // Deletion queue for cleanup

		void destroy();
        void createRenderPass(VkFormat colorFormat,
            VkFormat depthFormat,
            VkSampleCountFlagBits samples);

        VkRenderPass        m_renderPass{ VK_NULL_HANDLE };
		VkDevice m_device { VK_NULL_HANDLE };
	};
}
