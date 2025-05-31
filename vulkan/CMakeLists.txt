cmake_minimum_required(VERSION 3.31.5)

# Workaround for third-party CMakeLists that declare <3.5
set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE INTERNAL
    "Override minimum policy version for sub-projects")

project(VulkanProject LANGUAGES CXX)

# Use C++20
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# ─── Download & extract your textures/models as a ZIP ───────────────────────
# (this avoids the FetchContent_Populate deprecation and always
#  gives you a valid directory to copy from)
set(ASSETS_URL      "https://github.com/QuentinDemuynck-DAE/VulkanProjectFiles/archive/refs/heads/main.zip")
set(ASSETS_ZIP      "${CMAKE_BINARY_DIR}/VulkanAssets.zip")
set(ASSETS_DIR      "${CMAKE_BINARY_DIR}/VulkanAssets")
set(ASSETS_ROOTDir  "${ASSETS_DIR}/VulkanProjectFiles-main")

if (NOT EXISTS "${ASSETS_ROOTDir}")
  message(STATUS "Downloading Vulkan assets from ${ASSETS_URL}")
  file(DOWNLOAD
    "${ASSETS_URL}"
    "${ASSETS_ZIP}"
    SHOW_PROGRESS
  )
  message(STATUS "Extracting Vulkan assets to ${ASSETS_DIR}")
  file(ARCHIVE_EXTRACT
    INPUT   "${ASSETS_ZIP}"
    DESTINATION "${ASSETS_DIR}"
  )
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

# ─── Your executable & sources ──────────────────────────────────────────────
set(SOURCES
    src/main.cpp
 "src/core/Instance.cpp" "src/window/Window.cpp" "src/core/Device.cpp"  "src/core/SwapChain.cpp" "src/render/TextureArrayManager.cpp" "src/render/Texture.cpp" "src/render/Model.cpp" "src/render/Material.cpp" "src/render/Mesh.cpp" "src/render/Renderer.cpp" "src/resources/VulkanApp.cpp" "src/resources/Camera.cpp")
add_executable(${PROJECT_NAME} ${SOURCES})

# includes for your code + third-party libs
target_include_directories(${PROJECT_NAME} PUBLIC
    headers
    3rdParty/stb-master
    3rdParty/tinyobjloader
    src/core
    src/window
    src/render
    src/resources
    ${glm_SOURCE_DIR}
    ${vma_SOURCE_DIR}/include
)

# link GLFW so its include dirs (GLFW/glfw3.h) are added
target_link_libraries(${PROJECT_NAME} PRIVATE glfw)

# ─── Find & link Vulkan SDK ────────────────────────────────────────────────
# ─── Find & link Vulkan SDK ────────────────────────────────────────────────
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

set(SHADER_DIR       "${CMAKE_SOURCE_DIR}/vulkan/shaders")
set(SPIRV_OUTPUT_DIR "${CMAKE_BINARY_DIR}/shaders")
file(MAKE_DIRECTORY "${SPIRV_OUTPUT_DIR}")

# ─── Existing shaders ───────────────────────────────────────────────────────
set(VERT_SPV   "${SPIRV_OUTPUT_DIR}/shader.vert.spv")
set(FRAG_SPV   "${SPIRV_OUTPUT_DIR}/shader.frag.spv")

add_custom_command(
    OUTPUT "${VERT_SPV}"
    COMMAND ${GLSLC} "${SHADER_DIR}/shader.vert" -o "${VERT_SPV}"
    DEPENDS "${SHADER_DIR}/shader.vert"
    COMMENT "Compiling shader.vert → shader.vert.spv"
)

add_custom_command(
    OUTPUT "${FRAG_SPV}"
    COMMAND ${GLSLC} "${SHADER_DIR}/shader.frag" -o "${FRAG_SPV}"
    DEPENDS "${SHADER_DIR}/shader.frag"
    COMMENT "Compiling shader.frag → shader.frag.spv"
)

# ─── New deferred‐lighting shaders ───────────────────────────────────────────
set(FULLSCREEN_SPV "${SPIRV_OUTPUT_DIR}/fullscreen.vert.spv")
set(LIGHTING_SPV  "${SPIRV_OUTPUT_DIR}/lighting.frag.spv")

add_custom_command(
    OUTPUT "${FULLSCREEN_SPV}"
    COMMAND ${GLSLC} "${SHADER_DIR}/fullscreen.vert" -o "${FULLSCREEN_SPV}"
    DEPENDS "${SHADER_DIR}/fullscreen.vert"
    COMMENT "Compiling fullscreen.vert → fullscreen.vert.spv"
)

add_custom_command(
    OUTPUT "${LIGHTING_SPV}"
    COMMAND ${GLSLC} "${SHADER_DIR}/lighting.frag" -o "${LIGHTING_SPV}"
    DEPENDS "${SHADER_DIR}/lighting.frag"
    COMMENT "Compiling lighting.frag → lighting.frag.spv"
)

# ─── Glue them into a single “Shaders” target ────────────────────────────────
add_custom_target(Shaders ALL
    DEPENDS
      "${VERT_SPV}"
      "${FRAG_SPV}"
      "${FULLSCREEN_SPV}"
      "${LIGHTING_SPV}"
)

# Make sure your main executable target depends on “Shaders” so these run first
add_dependencies(${PROJECT_NAME} Shaders)

# ─── Post-build: copy shaders, textures & models ────────────────────────────
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    # 1) Copy entire SPIR-V folder
    COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${SPIRV_OUTPUT_DIR}"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders"

    # 2) Copy textures
    COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/textures"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${ASSETS_ROOTDir}/textures"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/textures"

    # 3) Copy models
    COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/models"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${ASSETS_ROOTDir}/models"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/models"

    COMMENT "Copying SPIR-V, textures & models to output directory"
)

