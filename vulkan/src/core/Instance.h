#pragma once

#include <vulkan/vulkan.h>
#include <string>
#include <vector>

namespace QVR {

    class Instance {
    public:
        Instance(const std::string& appName,
            uint32_t appVersion,
            const std::vector<const char*>& validationLayers = {},
            bool enableValidation = false);
        ~Instance();

        Instance(const Instance&) = delete;
        Instance& operator=(const Instance&) = delete;

        VkInstance get() const noexcept { return m_Instance; }
        bool validationEnabled() const noexcept { return m_enableValidationLayers; }
        const std::vector<const char*>& getExtensions() const noexcept { return m_Extensions; }



    private:
        
        //Temp to test 
        void Construct(const std::string& appName,
            uint32_t appVersion,
            const std::vector<const char*>& validationLayers = {},
            bool enableValidation = false);

        void createInstance(const std::string& appName, uint32_t appVersion);
        void setupDebugMessenger();
        bool checkValidationLayerSupport();
        std::vector<const char*> getRequiredExtensions();

        VkInstance                     m_Instance{ VK_NULL_HANDLE };
        VkDebugUtilsMessengerEXT       m_DebugMessenger{ VK_NULL_HANDLE };
        bool                           m_enableValidationLayers{ false };
        std::vector<const char*>       m_ValidationLayers;
        std::vector<const char*>       m_Extensions;
    };

} // namespace QVR
