// Device.cpp
#include "Device.h"
#include <set>
#include <stdexcept>
#include "helpers.h"

namespace QVR {

    Device::Device(const VkInstance instance,
        const Window& window,
        const std::vector<const char*>& validationLayers,
        const std::vector<const char*>& deviceExtensions)
        : m_Instance(instance),
        m_ValidationLayers(validationLayers),
        m_DeviceExtensions(deviceExtensions)
    {
        createSurface(window);
        pickPhysicalDevice();
        createLogicalDevice();
    }

    Device::~Device() {
        vkDestroyDevice(m_Device, nullptr);
        if (m_Surface != VK_NULL_HANDLE) {
            vkDestroySurfaceKHR(m_Instance, m_Surface, nullptr);
        }
    }

    void Device::createSurface(const Window& window) {
        if (glfwCreateWindowSurface(m_Instance, window.get(), nullptr, &m_Surface) != VK_SUCCESS) {
            throw std::runtime_error("Failed to create window surface");
        }
    }

    bool Device::isDeviceSuitable(VkPhysicalDevice device) const {
        auto indices = findQueueFamilies(device);
        if (!indices.isComplete()) {
            std::cerr << "missing queue families:"
                << " graphics=" << indices.graphicsFamily.has_value()
                << " present=" << indices.presentFamily.has_value()
                << "\n";
        }

        bool extensionsSupported = checkDeviceExtensionSupport(device);
        if (!extensionsSupported) {
            std::cerr << "missing device extensions\n";
        }

        bool swapChainAdequate = false;
        if (extensionsSupported) {
            auto details = querySwapChainSupport(device);
            swapChainAdequate = !details.formats.empty() && !details.presentModes.empty();
            if (!swapChainAdequate) {
                std::cerr << "swap?chain formats=" << details.formats.size()
                    << " presentModes=" << details.presentModes.size() << "\n";
            }
        }

        VkPhysicalDeviceFeatures features;
        vkGetPhysicalDeviceFeatures(device, &features);
        if (!features.samplerAnisotropy) {
            std::cerr << "missing samplerAnisotropy feature\n";
        }

        bool ok = indices.isComplete()
            && extensionsSupported
            && swapChainAdequate
            && features.samplerAnisotropy;
        std::cout << (ok ? "   YEs" : "   nope") << "\n";
        return ok;
    }


    void Device::pickPhysicalDevice() {
        // 1) Enumerate physical devices
        uint32_t deviceCount = 0;
        vkEnumeratePhysicalDevices(m_Instance, &deviceCount, nullptr);
        if (deviceCount == 0) {
            throw std::runtime_error("No GPUs with Vulkan support");
        }
        std::cout << "Found " << deviceCount << " device(s)\n";

        std::vector<VkPhysicalDevice> devices(deviceCount);
        vkEnumeratePhysicalDevices(m_Instance, &deviceCount, devices.data());

        // 2) Loop over each device and inspect it
        for (size_t i = 0; i < devices.size(); ++i) {
            VkPhysicalDevice d = devices[i];

            // 2a) Print name and type
            VkPhysicalDeviceProperties props;
            vkGetPhysicalDeviceProperties(d, &props);
            std::cout << "Device " << i << ": " << props.deviceName
                << " (type " << props.deviceType << ")\n";

            // 2b) List its supported extensions
            uint32_t extCount = 0;
            vkEnumerateDeviceExtensionProperties(d, nullptr, &extCount, nullptr);
            std::vector<VkExtensionProperties> available(extCount);
            vkEnumerateDeviceExtensionProperties(d, nullptr, &extCount, available.data());

            std::cout << "  Supported extensions (" << extCount << "):\n";
            for (auto& e : available) {
                std::cout << "    " << e.extensionName << "\n";
            }

            // 2c) List the ones we require
            std::cout << "  Required extensions:\n";
            for (auto& r : m_DeviceExtensions) {
                std::cout << "    " << r << "\n";
            }

            // 2d) Check suitability
            if (!isDeviceSuitable(d)) {
                std::cout << "  Device is NOT suitable.\n\n";
                continue;
            }

            // 2e) This device is good: store it and its queue indices
            m_PhysicalDevice = d;
            m_Indices = findQueueFamilies(d);
            std::cout << "  Device selected.\n\n";
            break;
        }

        // 3) If we never found one, error out
        if (m_PhysicalDevice == VK_NULL_HANDLE) {
            throw std::runtime_error("Failed to find a suitable GPU");
        }
    }



    QueueFamilyIndices Device::findQueueFamilies(VkPhysicalDevice device) const {
        QueueFamilyIndices indices;
        uint32_t count = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(device, &count, nullptr);
        std::vector<VkQueueFamilyProperties> families(count);
        vkGetPhysicalDeviceQueueFamilyProperties(device, &count, families.data());
        for (uint32_t i = 0; i < count; ++i) {
            if (families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)
                indices.graphicsFamily = i;
            VkBool32 present = VK_FALSE;
            vkGetPhysicalDeviceSurfaceSupportKHR(device, i, m_Surface, &present);
            if (present) indices.presentFamily = i;
            if (indices.isComplete()) break;
        }
        return indices;
    }

    bool Device::checkDeviceExtensionSupport(VkPhysicalDevice device) const {
        uint32_t count;
        vkEnumerateDeviceExtensionProperties(device, nullptr, &count, nullptr);
        std::vector<VkExtensionProperties> available(count);
        vkEnumerateDeviceExtensionProperties(device, nullptr, &count, available.data());
        std::set<std::string> required(m_DeviceExtensions.begin(), m_DeviceExtensions.end());
        for (auto& ext : available) required.erase(ext.extensionName);
        return required.empty();
    }

    SwapChainSupportDetails Device::querySwapChainSupport(VkPhysicalDevice device) const {
        SwapChainSupportDetails details;
        vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, m_Surface, &details.capabilities);
        uint32_t count;
        vkGetPhysicalDeviceSurfaceFormatsKHR(device, m_Surface, &count, nullptr);
        if (count > 0) {
            details.formats.resize(count);
            vkGetPhysicalDeviceSurfaceFormatsKHR(device, m_Surface, &count, details.formats.data());
        }
        vkGetPhysicalDeviceSurfacePresentModesKHR(device, m_Surface, &count, nullptr);
        if (count > 0) {
            details.presentModes.resize(count);
            vkGetPhysicalDeviceSurfacePresentModesKHR(device, m_Surface, &count, details.presentModes.data());
        }
        return details;
    }

    void Device::createLogicalDevice() {
        auto indices = m_Indices;
        std::set<uint32_t> families = { *indices.graphicsFamily, *indices.presentFamily };
        float prio = 1.0f;
        std::vector<VkDeviceQueueCreateInfo> qinfos;
        for (auto f : families) {
            VkDeviceQueueCreateInfo qi{ VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO };
            qi.queueFamilyIndex = f;
            qi.queueCount = 1;
            qi.pQueuePriorities = &prio;
            qinfos.push_back(qi);
        }
        VkPhysicalDeviceFeatures feats{};
        feats.samplerAnisotropy = VK_TRUE;
        VkDeviceCreateInfo ci{ VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO };
        ci.queueCreateInfoCount = static_cast<uint32_t>(qinfos.size());
        ci.pQueueCreateInfos = qinfos.data();
        ci.pEnabledFeatures = &feats;
        ci.enabledExtensionCount = static_cast<uint32_t>(m_DeviceExtensions.size());
        ci.ppEnabledExtensionNames = m_DeviceExtensions.data();
        if (!m_ValidationLayers.empty()) {
            ci.enabledLayerCount = static_cast<uint32_t>(m_ValidationLayers.size());
            ci.ppEnabledLayerNames = m_ValidationLayers.data();
        }
        if (vkCreateDevice(m_PhysicalDevice, &ci, nullptr, &m_Device) != VK_SUCCESS)
            throw std::runtime_error("Failed to create logical device");
        vkGetDeviceQueue(m_Device, *indices.graphicsFamily, 0, &m_GraphicsQueue);
        vkGetDeviceQueue(m_Device, *indices.presentFamily, 0, &m_PresentQueue);
    }

} // namespace QVR