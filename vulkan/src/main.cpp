#pragma once
// 1) Tell Vulkan we need Win32?surface support
#define VK_USE_PLATFORM_WIN32_KHR

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

// 3) Expose the Win32 HWND/HINSTANCE
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>

#include <vector>
#include <optional>
#include "helpers.h"

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEFAULT_ALIGNED_GENTYPES
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>


#include <chrono>

#include "../src/core/Instance.h"
#include "../src/core/Device.h"
#include "../src/window/Window.h"
#include "../src/core/SwapChain.h"
#include "../src/render/TextureArrayManager.h"
#include "../src/render/Material.h"
#include "../src/render/Model.h"
#include "../src/render/Texture.h"
#include "../src/render/Mesh.h"
#define NOMINMAX
#include <stdexcept>
#include <cstdlib>
#include <cstring>
#include "helpers.h"
#include <set>
#include <cstdint> // Necessary for uint32_t
#include <limits> // Necessary for std::numeric_limits
#include <algorithm> // Necessary for std::clamp

#define TINYOBJLOADER_IMPLEMENTATION
#include <tiny_obj_loader.h>

#include <unordered_map>

#include "VulkanApp.h"


int main() {
    QVR::VulkanAppl app;

    try {
        app.run();
    }
    catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}