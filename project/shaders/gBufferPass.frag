#version 450
#extension GL_KHR_vulkan_glsl : enable

layout(location = 0) in vec2 fragTexCoord;
layout(location = 1) in vec3 worldTangent;
layout(location = 2) in vec3 worldBitangent;
layout(location = 3) in vec3 worldNormal;

layout(location = 0) out vec4  gAlbedo;      
layout(location = 1) out vec4  gNormal;    
layout(location = 2) out vec2 gRoughness;   
layout(location = 3) out vec2 gMetallic; 

layout(set = 1, binding = 0) uniform sampler2D albedo;
layout(set = 1, binding = 1) uniform sampler2D normals;
layout(set = 1, binding = 2) uniform sampler2D rougness;
layout(set = 1, binding = 3) uniform sampler2D metallic;

vec3 decodeNormalMap(vec3 c) 
{
    return normalize(c * 2.0 - 1.0);
}

void main() 
{
   vec4  baseColor = texture(albedo,   fragTexCoord).rgba;

   if(baseColor.a < 0.95)
   {
        discard;
   }

   vec3  n      = decodeNormalMap(texture(normals,  fragTexCoord).rgb);
   float r         = texture(rougness, fragTexCoord).r;
   float m         = texture(metallic, fragTexCoord).r;

    mat3 TBN = mat3(normalize(worldTangent), normalize(worldBitangent), normalize(worldNormal));
    vec3 nWorld = normalize(TBN * n);

    vec3 nEnc = nWorld * 0.5 + 0.5;

   gAlbedo = vec4(baseColor.rgb, 1.0);
   gNormal = vec4(nEnc, 1.0);
   gRoughness = vec2(r, 0.0);
   gMetallic = vec2(m, 0.0);

}