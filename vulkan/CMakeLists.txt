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

# Shader Compiler (glslc)
set(GLSLC "${VULKAN_SDK_PATH}/Bin/glslc.exe")
message(STATUS "Using glslc: ${GLSLC}")

if (NOT EXISTS ${GLSLC})
    message(FATAL_ERROR "glslc.exe not found at ${GLSLC}. Check your Vulkan SDK installation.")
endif()

# Shader paths
set(SHADER_DIR "${CMAKE_SOURCE_DIR}/vulkan/shaders")
set(SPIRV_OUTPUT_DIR "${CMAKE_BINARY_DIR}/shaders")
file(MAKE_DIRECTORY ${SPIRV_OUTPUT_DIR})

set(SHADER_FILES
    "${SHADER_DIR}/shader.vert"
    "${SHADER_DIR}/shader.frag"
)

# Compiled shader output
set(VERT_SPV "${SPIRV_OUTPUT_DIR}/shader.vert.spv")
set(FRAG_SPV "${SPIRV_OUTPUT_DIR}/shader.frag.spv")

# Custom commands to compile shaders
add_custom_command(
    OUTPUT ${VERT_SPV}
    COMMAND ${GLSLC} ${SHADER_DIR}/shader.vert -o ${VERT_SPV}
    DEPENDS ${SHADER_DIR}/shader.vert
    COMMENT "Compiling vertex shader: shader.vert -> shader.vert.spv"
)

add_custom_command(
    OUTPUT ${FRAG_SPV}
    COMMAND ${GLSLC} ${SHADER_DIR}/shader.frag -o ${FRAG_SPV}
    DEPENDS ${SHADER_DIR}/shader.frag
    COMMENT "Compiling fragment shader: shader.frag -> shader.frag.spv"
)

# Custom target for shaders
add_custom_target(Shaders ALL
    DEPENDS ${VERT_SPV} ${FRAG_SPV}
)

# Copy SPIR-V shaders next to the executable so
# `<exe-dir>/shaders/...` really exists at run-time.
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    # make sure the shaders/ folder exists in the exe directory
    COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders"
    # copy both SPV files there
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${VERT_SPV}" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${FRAG_SPV}" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders/"
    COMMENT "Copying SPIR-V shaders into the executable directory"
)


# Ensure shaders compile before building the application
add_dependencies(${PROJECT_NAME} Shaders)

# Copy the textures folder to the output directory
add_custom_command(
    TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/vulkan/textures
    $<TARGET_FILE_DIR:${PROJECT_NAME}>/textures
)

add_custom_command(
    TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/vulkan/models
    $<TARGET_FILE_DIR:${PROJECT_NAME}>/models
)


   


