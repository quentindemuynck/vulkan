#version 450
#extension GL_KHR_vulkan_glsl : enable

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inColor;
layout(location = 2) in vec2 inTexCoord;
layout(location = 3) in vec3 worldNormal;

layout(set = 0, binding = 0) uniform LightVP 
{
    mat4 lightVP;
};

layout(set = 0, binding = 1) uniform LightView
{
    mat4 lightView;
};

layout(set = 0, binding = 2) uniform LightProj 
{
    mat4 lightProj;
};

layout(set =1, binding = 0) uniform MVP
{
    mat4 model;
    mat4 view;
    mat4 proj;
} mvp;


void main() 
{

    gl_Position = lightVP * mvp.model * vec4(inPosition, 1.0);
}