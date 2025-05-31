#version 450

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outColor;

layout(set = 2, binding = 0) uniform sampler2D gBuffer;

void main()
{
    
    vec3 albedo = texture(gBuffer, fragUV).rgb;
    outColor = vec4(albedo, 1.0);
}
