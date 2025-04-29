#pragma once

#include <vulkan/vulkan.h>
#include <vector>
#include <optional>
#include "../window/Window.h"
namespace QVR {

    struct QueueFamilyIndices {
        std::optional<uint32_t> graphicsFamily;
        std::optional<uint32_t> presentFamily;
        bool isComplete() const { return graphicsFamily.has_value() && presentFamily.has_value(); }
    };

    struct SwapChainSupportDetails {
        VkSurfaceCapabilitiesKHR              capabilities;
        std::vector<VkSurfaceFormatKHR>       formats;
        std::vector<VkPresentModeKHR>         presentModes;
    };

    class Device {
    public:
        // Construct Device and create surface from window
        Device(const VkInstance instance,
            const Window& window,
            const std::vector<const char*>& validationLayers = {},
            const std::vector<const char*>& deviceExtensions = { VK_KHR_SWAPCHAIN_EXTENSION_NAME });
        ~Device();

        // non-copyable
        Device(const Device&) = delete;
        Device& operator=(const Device&) = delete;

        VkPhysicalDevice physical() const noexcept { return m_PhysicalDevice; }
        VkDevice         logical()  const noexcept { return m_Device; }
        VkQueue          graphicsQueue() const noexcept { return m_GraphicsQueue; }
        VkQueue          presentQueue()  const noexcept { return m_PresentQueue; }
		VkSurfaceKHR     surface() const noexcept { return m_Surface; }
        QueueFamilyIndices getQueueFamilies() const noexcept { return m_Indices; }

        bool isDeviceSuitable(VkPhysicalDevice device) const;
        SwapChainSupportDetails querySwapChainSupport(VkPhysicalDevice device) const;
        QueueFamilyIndices   findQueueFamilies(VkPhysicalDevice device) const;



    private:
        void                 pickPhysicalDevice();
        bool                 checkDeviceExtensionSupport(VkPhysicalDevice device) const;
        void                 createSurface(const Window& window);
        void                 createLogicalDevice();

        const VkInstance m_Instance;
        VkSurfaceKHR             m_Surface{ VK_NULL_HANDLE };
        VkPhysicalDevice         m_PhysicalDevice{ VK_NULL_HANDLE };
        VkDevice                 m_Device{ VK_NULL_HANDLE };
        VkQueue                  m_GraphicsQueue{ VK_NULL_HANDLE };
        VkQueue                  m_PresentQueue{ VK_NULL_HANDLE };
        QueueFamilyIndices       m_Indices;
        std::vector<const char*> m_ValidationLayers;
        std::vector<const char*> m_DeviceExtensions;
    };

} // namespace QVR