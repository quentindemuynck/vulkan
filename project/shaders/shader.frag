#version 450
#extension GL_KHR_vulkan_glsl : enable

layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec2 fragTexCoord;


layout(location = 0) out vec4 outColor;

layout(set = 1, binding = 0) uniform sampler2D albedo;

void main() 
{
    outColor = texture(albedo, fragTexCoord * 2.0);
}