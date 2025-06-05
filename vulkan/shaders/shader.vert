#version 450

layout(push_constant) uniform PushConstants {
    mat4 model;
} pc;

layout(set = 0, binding = 0) uniform UniformBufferObject {
    mat4 view;
    mat4 proj;
} ubo;

// Vertex inputs
layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUV;
layout(location = 3) in vec3 inTangent;
layout(location = 4) in vec3 inBitangent;

// Outputs to fragment
layout(location = 0) out vec2   fragUV;
layout(location = 1) out vec3   worldTangent;
layout(location = 2) out vec3   worldBitangent;
layout(location = 3) out vec3   worldNormal;
layout(location = 4) out vec3   worldPos;    

void main() {
    vec4 worldPos4 = pc.model * vec4(inPosition, 1.0);
    worldPos = worldPos4.xyz;

    mat3 normalMatrix = transpose(inverse(mat3(pc.model)));

    worldTangent   = normalize(normalMatrix * inTangent);
    worldBitangent = normalize(normalMatrix * inBitangent);
    worldNormal    = normalize(normalMatrix * inNormal);


    fragUV = inUV;

    gl_Position = ubo.proj * ubo.view * worldPos4;
}
