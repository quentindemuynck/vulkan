#pragma once
#define NOMINMAX
#include <stdexcept>
#include <cstdlib>
#include "main.h"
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