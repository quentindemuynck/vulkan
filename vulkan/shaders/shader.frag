#version 450

layout(location = 0) in vec2 fragUV;


layout(set = 1, binding = 0) uniform sampler2D albedoTexture;

layout(location = 0) out vec4 outColor;

void main() {
    // Sample your diffuse/albedo at fragUV and write it into the G-buffer color
    outColor = texture(albedoTexture, fragUV);
}
