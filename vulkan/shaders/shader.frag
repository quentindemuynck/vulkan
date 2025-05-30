#version 450

layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec2 fragTexCoord;

layout(location = 0) out vec4 outColor;
layout(location = 1) out vec4 gbufferOut;
layout(set = 1, binding = 0) uniform sampler2D texSampler;

void main() {
    vec4 sampled = texture(texSampler, fragTexCoord);

    outColor   = sampled;  
    gbufferOut = sampled;  
}
