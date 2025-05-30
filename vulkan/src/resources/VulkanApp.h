#pragma once

#include "Camera.h"
#include "Renderer.h"
#include "Model.h"
#include "Material.h"
#include "Texture.h"
#include "Mesh.h"
#include "Instance.h"
#include "SwapChain.h"

namespace QVR {
    class VulkanAppl {
    public:
        void run();
        GLFWwindow* getWindow() const { return m_Window->get(); }

        VulkanAppl();
        ~VulkanAppl();

    private:
        void initVulkan();
        void mainLoop();
        void update(float deltaTime);
        void cleanup();

        void createInstanceAndDevices();
        void loadAssets();

        //Vulkan stuff
        static void framebufferResizeCallback(GLFWwindow* window, int width, int height)
        {
            auto app = reinterpret_cast<VulkanAppl*>(glfwGetWindowUserPointer(window));
            app->m_FramebufferResized = true;
        }
        Window* m_Window;
        Instance* m_Instance;
        Device* m_Device;
        SwapChain* m_SwapChain;
        Renderer* m_Renderer;

        // Rendering
        std::vector<Model*> m_Models;
        std::vector<Material*> m_Materials;
        std::vector<Texture*> m_Textures;
        Camera* m_Camera;

        uint32_t m_CurrentFrame{ 0 };
        bool m_FramebufferResized{ false };
    };
}
