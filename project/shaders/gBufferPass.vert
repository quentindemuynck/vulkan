#version 450
#extension GL_KHR_vulkan_glsl : enable

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec3 inTangent;
layout(location = 3) in vec2 inTexCoord;

layout(location = 0) out vec2 outFragCoord;
layout(location = 1) out vec3 outWorldTangent;
layout(location = 2) out vec3 outWorldBitangent;
layout(location = 3) out vec3 outWorldNormal;

layout(set =0, binding = 0) uniform MVP
{
    mat4 model;
    mat4 view;
    mat4 proj;
} mvp;


void main() 
{
    // Pos
    vec4 worldPos = mvp.model * vec4(inPosition, 1.0);
    gl_Position = mvp.proj * mvp.view * worldPos;

    // UV
    outFragCoord = inTexCoord;

    // Build TBN in WORLD space
    mat3 M = mat3(mvp.model);

    vec3 N = normalize(M * inNormal);
    vec3 T = normalize(M * inTangent);

    // RIGHT HANDED
    vec3 B = normalize(cross(N, T));

    // Re-orthogonalize T and B
    T = normalize(T - N * dot(N, T));

    outWorldNormal = N;
    outWorldTangent = T;
    outWorldBitangent = B;
}