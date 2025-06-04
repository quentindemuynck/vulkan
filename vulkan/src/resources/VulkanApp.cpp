#include "VulkanApp.h"

using namespace QVR;

VulkanAppl::VulkanAppl() {
    m_Window = new Window(800, 600, "Vulkan Renderer");
    m_Camera = new Camera(
        /* speed */       2.5f,
        /* sensitivity */ 0.1f,
        /* FOV */        45.0f,
        /* position */   glm::vec3(2.0f, 2.0f, 2.0f),  
        /* worldUp */    glm::vec3(0.0f, 1.0f, 0.0f),  
        /* yaw */        0.0f,                       
        /* pitch */      0.0f                        
    );

    m_Camera->LookAt(glm::vec3(0.0f, 0.0f, 0.0f));
    createInstanceAndDevices();
}

VulkanAppl::~VulkanAppl() {
    cleanup();
}

void VulkanAppl::createInstanceAndDevices() {
    m_Instance = new Instance(
        "MyVulkanApp",
        VK_MAKE_VERSION(1, 0, 0),
        { "VK_LAYER_KHRONOS_validation" },
#ifndef NDEBUG
        true
#else
        false
#endif
    );

    m_Device = new Device(
        m_Instance->get(),
        *m_Window,
        std::vector<const char*>{"VK_LAYER_KHRONOS_validation"},
        std::vector<const char*>{VK_KHR_SWAPCHAIN_EXTENSION_NAME}
    );

    m_SwapChain = new SwapChain(*m_Device, *m_Window);
}

void VulkanAppl::loadAssets() {

    // In case I want to reuse some textures later I could also make a new array of that model with the textures and then push that back to models
    std::vector<std::string> TEXTURE_PATHS = { "textures/viking_room.png" };
    std::vector<std::string> MODEL_PATHS = { "models/viking_room.obj"};

    for (const auto& path : TEXTURE_PATHS) {
        Texture* tex = new Texture(*m_Device);
        tex->loadFromFile(path);
        m_Textures.push_back(tex);
    }

    for (auto& tex : m_Textures) {
        Material* mat = new Material(*m_Device, m_Renderer->getTextureLayout());
        mat->setTextures({ tex });
        m_Materials.push_back(mat);
    }

   //int idx{};
   //for (const auto& path : MODEL_PATHS) {
   //    Model* mdl = new Model(*m_Device);
   //    mdl->loadFromOBJ(path);
   //    mdl->setMaterial(m_Materials.at(idx));
   //    idx++;
   //	m_Models.push_back(mdl);
   //}

    Model* sponzaModel = new Model(*m_Device);
    
    try {
        sponzaModel->loadFromGLTF("models/Sponza/Sponza.gltf");
    }
    catch (const std::runtime_error& e) {
        std::cerr << "Failed to load Sponza: " << e.what() << std::endl;
        return;
    }
    sponzaModel->setMaterial(m_Materials.at(0));
    m_Models.push_back(sponzaModel);
    m_Models.at(0)->scale(glm::vec3{ 0.005,0.005,0.005 });
}

void VulkanAppl::initVulkan() {
    m_Renderer = new Renderer(*m_Device, *m_SwapChain, m_FramebufferResized);
    loadAssets();
}

void VulkanAppl::mainLoop() {
    while (!glfwWindowShouldClose(m_Window->get())) {
        static auto lastTime = std::chrono::high_resolution_clock::now();

        auto   currentTime = std::chrono::high_resolution_clock::now();
        float  deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();

        glfwPollEvents();
        m_Camera->ProcessInput(m_Window, deltaTime);
        update(deltaTime);
        m_Renderer->drawFrame(m_Models, m_CurrentFrame, *m_Camera);
        m_CurrentFrame = (m_CurrentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
        lastTime = currentTime;
    }
    vkDeviceWaitIdle(m_Device->logical());
}

void VulkanAppl::update(float deltaTime)
{
    float  angularSpeed = 1.0f; // rad/s
    float  angle = angularSpeed * deltaTime;

    for (auto* model : m_Models)
    {
        //model->rotate(angle, glm::vec3(0, 0, 1));
    }
}



void VulkanAppl::cleanup() {
    //Clean up
    for (auto mdl : m_Models) {
        mdl->cleanup();
        delete mdl;
    }
    m_Models.clear();


// materials
    for (auto& mat : m_Materials) {
        mat->cleanup();
    }
    m_Materials.clear();

    // textures
    for (auto& tex : m_Textures) {
        tex->cleanup();
    }
    m_Textures.clear();

    // Delete in reverse order!!!!
    delete m_Renderer;
    m_Renderer = nullptr;
    delete m_SwapChain;
    m_SwapChain = nullptr;
    delete m_Device;
    m_Device = nullptr;
    delete m_Instance;
    m_Instance = nullptr;
    delete m_Window;
    m_Window = nullptr;
    delete m_Camera;
    m_Camera = nullptr;

    glfwTerminate();
}

void VulkanAppl::run() {
    initVulkan();
    mainLoop();
    cleanup();
}