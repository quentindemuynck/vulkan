#version 450

// ----------------------------------------------------------------------------
// PUSH CONSTANT (contains only model matrix)
// ----------------------------------------------------------------------------
layout(push_constant) uniform PushConstants {
    mat4 model;  
} pc;

// ----------------------------------------------------------------------------
// UBO (contains view & proj) at set = 0, binding = 0
// ----------------------------------------------------------------------------
layout(set = 0, binding = 0) uniform UniformBufferObject {
    mat4 view;
    mat4 proj;
} ubo;

// ----------------------------------------------------------------------------
// Vertex input (position only for depth‐only pass)
// ----------------------------------------------------------------------------
layout(location = 0) in vec3 inPosition;

void main() {
    // Transform into world space using push‐constant model matrix
    vec4 worldPos = pc.model * vec4(inPosition, 1.0);

    // Standard view‐projection using the UBO
    gl_Position = ubo.proj * ubo.view * worldPos;
}
