#version 450
#extension GL_KHR_vulkan_glsl : enable

layout(location = 0) in vec3 fragNormal;
layout(location = 1) in vec2 fragTexCoord;
layout(location = 2) in vec3 fragTangent;

layout(location = 0) out vec4 outColor;

layout(set = 1, binding = 0) uniform sampler2D albedo;
layout(set = 1, binding = 1) uniform sampler2D normals;
layout(set = 1, binding = 2) uniform sampler2D rougness;
layout(set = 1, binding = 3) uniform sampler2D metallic;


void main() 
{
    vec4 normals = texture(normals, fragTexCoord);
    vec4 rougness = texture(rougness, fragTexCoord);
    vec4 metallic = texture(metallic, fragTexCoord);

    outColor = texture(albedo, fragTexCoord);
}