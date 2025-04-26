cmake_minimum_required(VERSION 3.31.5)

# Workaround for third-party CMakeLists that declare <3.5
set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE INTERNAL
    "Override minimum policy version for sub-projects")


# Project name
project(VulkanProject)

# Set C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Source files
set(SOURCES 
    "src/main.cpp")

# Create the executable
add_executable(${PROJECT_NAME} ${SOURCES})

# Ensure header files are included
target_include_directories(${PROJECT_NAME} PUBLIC headers)
target_include_directories(${PROJECT_NAME} PUBLIC 3rdParty/stb-master)
target_include_directories(${PROJECT_NAME} PUBLIC 3rdParty/tinyobjloader)

# Find Vulkan
find_package(Vulkan REQUIRED)
if (Vulkan_FOUND)
    target_include_directories(${PROJECT_NAME} PUBLIC ${Vulkan_INCLUDE_DIRS})
    target_link_libraries(${PROJECT_NAME} PRIVATE ${Vulkan_LIBRARIES})

    get_filename_component(VULKAN_SDK_PATH ${Vulkan_INCLUDE_DIRS} DIRECTORY)
    message(STATUS "Vulkan SDK path: ${VULKAN_SDK_PATH}")
else()
    message(FATAL_ERROR "Vulkan not found")
endif()

# GLM
include(FetchContent)
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 0.9.9.8
)
FetchContent_MakeAvailable(glm)
target_include_directories(${PROJECT_NAME} PUBLIC ${glm_SOURCE_DIR})

# GLFW
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.3.4
)
FetchContent_MakeAvailable(glfw)
target_link_libraries(${PROJECT_NAME} PRIVATE glfw)

# VMA
FetchContent_Declare(
    vma
    GIT_REPOSITORY https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator.git
    GIT_TAG v3.0.1
)
FetchContent_MakeAvailable(vma)
target_include_directories(${PROJECT_NAME} PUBLIC ${vma_SOURCE_DIR}/include)

   


