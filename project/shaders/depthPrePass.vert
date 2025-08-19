#version 450
#extension GL_KHR_vulkan_glsl : enable

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inColor;
layout(location = 2) in vec2 inTexCoord;
layout(location = 3) in vec3 worldNormal;

layout(set =0, binding = 0) uniform MVP
{
    mat4 model;
    mat4 view;
    mat4 proj;
} mvp;

layout(location = 0) out vec2 outFragCoord;

void main() 
{
    gl_Position = mvp.proj * mvp.view * mvp.model * vec4(inPosition, 1.0);
    outFragCoord = inTexCoord;

}