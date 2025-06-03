#version 450

layout(push_constant) uniform PushConstants {
    mat4 model;
} pc;

layout(set = 0, binding = 0) uniform UniformBufferObject {
    mat4 view;
    mat4 proj;
} ubo;

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inColor;
layout(location = 2) in vec2 inUV;

layout(location = 0) out vec2 fragUV;

void main() {
    vec4 worldPos4 = pc.model * vec4(inPosition, 1.0);
    fragUV = inUV;
    gl_Position = ubo.proj * ubo.view * worldPos4;
}
