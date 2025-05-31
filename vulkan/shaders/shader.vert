#version 450

// ────────────────────────────────────────────────────────────────────────────────
// Vertex Inputs
layout(location = 0) in vec3 inPosition;   // model-space position
layout(location = 1) in vec3 inColor;      // vertex color
layout(location = 2) in vec2 inTexCoord;   // vertex UV

// ────────────────────────────────────────────────────────────────────────────────
// Vertex → Fragment Outputs
layout(location = 0) out vec2 fragTexCoord; // UV passed to fragment
layout(location = 1) out vec3 fragColor;    // Color passed to fragment

// ────────────────────────────────────────────────────────────────────────────────
// Push Constant: only the model matrix (64 bytes)
layout(push_constant) uniform PushConstants {
    mat4 model;  // 4×4 matrix = 64 bytes
} pc;

// ────────────────────────────────────────────────────────────────────────────────
// Uniform Buffer Object at set 0, binding 0: view and projection matrices
layout(set = 0, binding = 0) uniform UniformBufferObject {
    mat4 view;
    mat4 proj;
} ubo;

void main() {
    // 1) Compute clip-space position: proj × view × model × position
    gl_Position = ubo.proj * ubo.view * pc.model * vec4(inPosition, 1.0);

    // 2) Forward the color and UV coordinates to the fragment shader
    fragColor    = inColor;
    fragTexCoord = inTexCoord;
}
