#include "VulkanApp.h"

#include "Light.h"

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

    Model* sponzaModel = new Model(*m_Device, *m_Renderer);
    
    try {
        sponzaModel->loadFromGLTF("models/Sponza/Sponza.gltf");
    }
    catch (const std::runtime_error& e) {
        std::cerr << "Failed to load Sponza: " << e.what() << std::endl;
        return;
    }
    m_Models.push_back(sponzaModel);
    //m_Models.at(0)->scale(glm::vec3{ 0.008,0.008,0.008 });

   // Directional Sunlight
    Light sun{};
    sun.type = LightType::Directional;
    sun.color = glm::vec4(1.0f);  // white sunlight
    sun.direction = glm::normalize(glm::vec4(-0.3f, -1.0f, -0.2f, 0.0f)); // soft diagonal sun
    sun.illuminance = 0.50f; // stronger for outdoor look
    sun.position = glm::vec4(0.0f); // unused
    sun.intensity = 0.0f;
    sun.range = 0.0f;
    m_Renderer->addLight(sun);
    
    // Ambient fill light (simulated with a very weak directional light)
    Light ambient{};
    ambient.type = LightType::Directional;
    ambient.color = glm::vec4(0.3f, 0.3f, 0.4f, 0.0f); // cool ambient tint
    ambient.direction = glm::normalize(glm::vec4(0.0f, -1.0f, 0.0f, 0.0f));
    ambient.illuminance = 1.0f;
    ambient.position = glm::vec4(0.0f);
    ambient.intensity = 0.0f;
    ambient.range = 0.0f;
    m_Renderer->addLight(ambient);

    Light lionLight{};
    lionLight.type = LightType::Point;
    lionLight.color = glm::vec4(0.2f, 1.0f, 0.2f, 0.0f); // vivid green
    lionLight.position = glm::vec4(-7.19477, 1.68446, -0.622794, 0.0f); 
    lionLight.intensity = 2000.0f; // strong
    lionLight.range = 2.f; // localized effect
    lionLight.direction = glm::vec4(0.0f); // not used for point light
    lionLight.illuminance = 0.0f;
    m_Renderer->addLight(lionLight);

    Light randomLight{};
    randomLight.type = LightType::Point;
    randomLight.color = glm::vec4(0.9f, 0.5f, 0.2f, 0.0f); // vivid green
    randomLight.position = glm::vec4(0.450647, 1.52719, -0.132459, 0.0f); 
    randomLight.intensity = 500.0f; // strong
    randomLight.range = 4.f; // localized effect
    randomLight.direction = glm::vec4(0.0f); // not used for point light
    randomLight.illuminance = 0.0f;
    m_Renderer->addLight(randomLight);

    // Point light inside arch
    Light innerLight{};
    innerLight.type = LightType::Point;
    innerLight.color = glm::vec4(1.0f, 0.9f, 0.7f, 0.0f); // warm indoor light
    innerLight.position = glm::vec4(0.0f, 3.5f, 0.0f, 0.0f); // middle hall area
    innerLight.intensity = 20.0f;
    innerLight.range = 4.0f;
    innerLight.direction = glm::vec4(0.0f); // not used
    innerLight.illuminance = 0.0f;
    m_Renderer->addLight(innerLight);

    // Point light near side columns
    Light columnLight{};
    columnLight.type = LightType::Point;
    columnLight.color = glm::vec4(1.0f, 0.6f, 0.4f, 0.0f);
    columnLight.position = glm::vec4(-5.0f, 2.0f, 3.0f, 0.0f);
    columnLight.intensity = 20.0f;
    columnLight.range = 4.0f;
    columnLight.direction = glm::vec4(0.0f);
    columnLight.illuminance = 0.0f;
    m_Renderer->addLight(columnLight);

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