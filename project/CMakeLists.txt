cmake_minimum_required(VERSION 3.31.5)


option(USE_VLD "Enable Visual Leak Detector in Debug builds (MSVC only)" ON)


# Workaround for third-party CMakeLists that declare <3.5
set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE INTERNAL
    "Override minimum policy version for sub-projects")

project(VulkanProject LANGUAGES CXX)

# Use C++20
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# ─── Download & extract textures/models as a ZIP ───────────────────────
set(ASSETS_URL      "https://github.com/QuentinDemuynck-DAE/VulkanProjectFiles/archive/refs/heads/main.zip")
set(ASSETS_ZIP      "${CMAKE_BINARY_DIR}/VulkanAssets.zip")
set(ASSETS_DIR      "${CMAKE_BINARY_DIR}/VulkanAssets")
set(ASSETS_ROOTDir  "${ASSETS_DIR}/VulkanProjectFiles-main")

if (NOT EXISTS "${ASSETS_ROOTDir}")
  message(STATUS "Downloading Vulkan assets from ${ASSETS_URL}")
  file(DOWNLOAD "${ASSETS_URL}" "${ASSETS_ZIP}" SHOW_PROGRESS)
  message(STATUS "Extracting Vulkan assets to ${ASSETS_DIR}")
  file(ARCHIVE_EXTRACT INPUT "${ASSETS_ZIP}" DESTINATION "${ASSETS_DIR}")
endif()

# ─── GLM ───────────────────────────────────────────────────────────────────
FetchContent_Declare(
  glm
  GIT_REPOSITORY https://github.com/g-truc/glm.git
  GIT_TAG        0.9.9.8
)
FetchContent_MakeAvailable(glm)

# ─── GLFW ──────────────────────────────────────────────────────────────────
FetchContent_Declare(
  glfw
  GIT_REPOSITORY https://github.com/glfw/glfw.git
  GIT_TAG        3.3.4
)
FetchContent_MakeAvailable(glfw)

# ─── VMA ────────────────────────────────────────────────────────────────────
FetchContent_Declare(
  vma
  GIT_REPOSITORY https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator.git
  GIT_TAG        v3.0.1
)
FetchContent_MakeAvailable(vma)

# ─── Assimp ────────────────────────────────────────────────────────────────
FetchContent_Declare(
  assimp
  GIT_REPOSITORY https://github.com/assimp/assimp.git
  GIT_TAG        v5.2.5
)
FetchContent_MakeAvailable(assimp)

# ─── executable & sources ──────────────────────────────────────────────
set(SOURCES
    src/main.cpp
    src/core/application.cpp 
    src/core/window.cpp 
    src/core/camera.cpp 
    src/vulkan/vulkanContext.cpp
    src/vulkan/setup/debugMessenger.cpp
    src/vulkan/setup/instanceManager.cpp 
    src/vulkan/setup/physicalDeviceManager.cpp 
    src/vulkan/setup/logicalDeviceManager.cpp 
    src/vulkan/presentation/windowSurface.cpp
    src/vulkan/presentation/swapChain.cpp
    src/vulkan/presentation/pipeline/pipeline.cpp
    src/vulkan/presentation/pipeline/shader.cpp 
    src/vulkan/presentation/pipeline/renderPass.cpp 
    src/vulkan/presentation/render/pass/Ipass.h 
    src/vulkan/presentation/render/pass/simpleShaderPass.cpp
    src/vulkan/presentation/render/pass/equirectToCubePass.cpp
    src/vulkan/presentation/render/renderer.cpp
    src/vulkan/commands/commandPool.cpp 
    src/vulkan/syncObjects/fence.cpp 
    src/vulkan/syncObjects/semaphore.cpp 
    src/vulkan/syncObjects/syncObjects.cpp 
    src/scene/model.cpp
    src/scene/scene.cpp
    src/scene/material.cpp
    src/scene/texture.cpp
    src/vulkan/helper/buffer.cpp 
    src/vulkan/helper/image.cpp
    src/vulkan/helper/deviceAllocator.cpp 
    src/vulkan/helper/vmaImpl.cpp 
    src/vulkan/descriptor/descriptorAllocator.cpp 
    src/vulkan/descriptor/descriptorSetLayout.cpp 
    src/vulkan/descriptor/descriptorStructs.h
    src/vulkan/descriptor/descriptorWriter.cpp 
    src/vulkan/descriptor/descriptorWriter.h 
    src/vulkan/helper/sampler.cpp 
    src/vulkan/descriptor/descriptorSets.cpp 
    src/core/input.cpp 
    src/vulkan/helper/functions.h 
    src/vulkan/presentation/render/pass/depthPrePass.cpp 
    src/vulkan/presentation/render/pass/gBufferPass.cpp 
    src/vulkan/presentation/render/pass/lightingPass.cpp 
    src/vulkan/presentation/render/pass/blitPass.cpp
    src/scene/light.cpp   
    src/vulkan/presentation/render/pass/shadowMapping.cpp 
    src/vulkan/helper/samplers.cpp)

add_executable(${PROJECT_NAME} ${SOURCES})

# includes for your code + third-party libs
target_include_directories(${PROJECT_NAME} PUBLIC
    headers
    3rdParty/stb-master
    3rdParty/tinyobjloader
    src/core
    src
    src/util
    src/vulkan
    src/vulkan/setup
    src/vulkan/presentation
    src/vulkan/presentation/pipeline
    src/vulkan/presentation/render
    src/vulkan/presentation/render/pass
    src/vulkan/helper
    src/vulkan/commands
    src/vulkan/syncObjects
    src/vulkan/descriptor
    src/scene
    ${glm_SOURCE_DIR}
    ${vma_SOURCE_DIR}/include
)

if (MSVC AND CMAKE_BUILD_TYPE MATCHES "Debug")
  set(VLD_ROOT "C:/Program Files (x86)/Visual Leak Detector")

  set(VLD_INCLUDE_DIR "${VLD_ROOT}/include")
  set(VLD_LIBRARY_DIR "${VLD_ROOT}/lib/Win64")

  if (EXISTS "${VLD_INCLUDE_DIR}/vld.h" AND EXISTS "${VLD_LIBRARY_DIR}/vld.lib")
    message(STATUS "Using VLD from ${VLD_ROOT}")
    target_include_directories(${PROJECT_NAME}  PRIVATE "${VLD_INCLUDE_DIR}")
    target_link_libraries(${PROJECT_NAME}  PRIVATE "${VLD_LIBRARY_DIR}/vld.lib")
    target_compile_definitions(${PROJECT_NAME}  PRIVATE HAVE_VLD=1)
  else()
    message(STATUS "VLD not found; building without it.")
  endif()
endif()


# ─── link deps ──────────────────────────────────────────────────────────────
target_link_libraries(${PROJECT_NAME} PRIVATE glfw)
target_include_directories(${PROJECT_NAME} PUBLIC ${assimp_SOURCE_DIR}/include)
target_link_libraries(${PROJECT_NAME} PRIVATE assimp)

# ─── Vulkan ─────────────────────────────────────────────────────────────────
find_package(Vulkan REQUIRED)
if (Vulkan_FOUND)
    target_include_directories(${PROJECT_NAME} PUBLIC ${Vulkan_INCLUDE_DIRS})
    target_link_libraries(${PROJECT_NAME} PRIVATE ${Vulkan_LIBRARIES})
    get_filename_component(VULKAN_SDK_PATH ${Vulkan_INCLUDE_DIRS} DIRECTORY)
    message(STATUS "Vulkan SDK path: ${VULKAN_SDK_PATH}")
else()
    message(FATAL_ERROR "Vulkan not found")
endif()

set(GLSLC "${VULKAN_SDK_PATH}/Bin/glslc.exe")
if (NOT EXISTS ${GLSLC})
    message(FATAL_ERROR "glslc not found at ${GLSLC}")
endif()

# ─── Shaders ────────────────────────────────────────────────────────────────
set(SHADER_DIR        "${CMAKE_SOURCE_DIR}/project/shaders")
set(SPIRV_OUTPUT_DIR  "${CMAKE_BINARY_DIR}/shaders")
file(MAKE_DIRECTORY "${SPIRV_OUTPUT_DIR}")

file(GLOB_RECURSE ALL_SHADER_SOURCES
     RELATIVE "${SHADER_DIR}"
     "${SHADER_DIR}/*.vert"
     "${SHADER_DIR}/*.frag"
)

set(SPIRV_TARGETS "")
foreach(SHADER_SRC IN LISTS ALL_SHADER_SOURCES)
    get_filename_component(SHADER_NAME "${SHADER_SRC}" NAME)
    get_filename_component(BASE_NAME "${SHADER_NAME}" NAME_WE)
    get_filename_component(EXT      "${SHADER_NAME}" EXT)
    string(REPLACE "." "" EXT_CLEAN "${EXT}")

    set(OUT_FILE "${SPIRV_OUTPUT_DIR}/${BASE_NAME}.${EXT_CLEAN}.spv")
    list(APPEND SPIRV_TARGETS "${OUT_FILE}")

    add_custom_command(
        OUTPUT "${OUT_FILE}"
        COMMAND "${GLSLC}" "${SHADER_DIR}/${SHADER_SRC}" -o "${OUT_FILE}"
        DEPENDS "${SHADER_DIR}/${SHADER_SRC}"
        COMMENT "Compiling ${SHADER_SRC} to ${BASE_NAME}.${EXT_CLEAN}.spv"
        VERBATIM
    )
endforeach()

add_custom_target(Shaders ALL DEPENDS ${SPIRV_TARGETS})
add_dependencies(${PROJECT_NAME} Shaders)

# ─── Post-build: copy assets ────────────────────────────────────────────────
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${SPIRV_OUTPUT_DIR}" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders"

    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${PROJECT_NAME}>/textures"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${ASSETS_ROOTDir}/textures" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/textures"

    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${PROJECT_NAME}>/models"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${ASSETS_ROOTDir}/models" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/models"

    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${PROJECT_NAME}>/scenes"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${ASSETS_ROOTDir}/scenes" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/scenes"

    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:${PROJECT_NAME}>/hdrImages"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${ASSETS_ROOTDir}/hdrImages" "$<TARGET_FILE_DIR:${PROJECT_NAME}>/hdrImages"

    COMMENT "Copying SPIR-V, textures, models & scenes to output directory"
)
