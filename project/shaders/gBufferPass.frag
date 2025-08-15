#version 450
#extension GL_KHR_vulkan_glsl : enable

layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec2 fragTexCoord;

layout(location = 0) out vec4  gAlbedo;      
layout(location = 1) out vec4  gNormal;    
layout(location = 2) out vec2 gRoughness;   
layout(location = 3) out vec2 gMetallic; 

layout(set = 1, binding = 0) uniform sampler2D albedo;
layout(set = 1, binding = 1) uniform sampler2D normals;
layout(set = 1, binding = 2) uniform sampler2D rougness;
layout(set = 1, binding = 3) uniform sampler2D metallic;


void main() 
{
   gAlbedo = vec4(texture(albedo, fragTexCoord).rgb, 1.0);
   gNormal = vec4(texture(normals, fragTexCoord).rgb, 1.0);
   gRoughness = vec2(texture(rougness, fragTexCoord).r, 0.0);
   gMetallic = vec2(texture(metallic, fragTexCoord).r, 0.0);

}