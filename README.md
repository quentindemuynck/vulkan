# VulkanProject – Real-Time Renderer

**Author:** Quentin Demuynck  
**GitHub:** [graphics-programming-2-vulkan-project-QuentinDemuynck-DAE](https://github.com/Howest-DAE-GD/graphics-programming-2-vulkan-project-QuentinDemuynck-DAE)

This project is a real-time rendering pipeline built using Vulkan, developed as part of a graphics programming course.

## Features

- **Physically-Based Rendering (PBR)**:
  - Supports models with **albedo**, **normal**, **roughness** , and **metalness** maps.
- **Lighting**:
  - Integrated **directional** and **point light** support.
  - Lighting results are accumulated and output to an **HDR image**.
- **Modular Pipeline**:
  - Clean separation of Vulkan objects and rendering stages (pipeline, descriptor sets, command buffers, etc.).
- **Scene Loading**:
  - Basic model loading and material setup from external assets. and gltf scene loading.
- **IBL**
  - diffuse irradiance from HDRi images + skybox
- **Shadow maps for directional lights**
- **deffered rendering pipeline**
-**converts HDRi images to cubemaps**

## expected updates
- improving performance + resource management
- shadow cubemaps for point lights
