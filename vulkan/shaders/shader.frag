#version 450

layout(location = 0) in vec2 fragUV;


layout(set = 1, binding = 0) uniform sampler2D albedoTexture;
layout(set = 1, binding = 1) uniform sampler2D normalTexture;
layout(set = 1, binding = 2) uniform sampler2D metallicTexture;
layout(set = 1, binding = 3) uniform sampler2D roughnessTexture;



layout(location = 0) out vec4 outColor;
layout(location = 1) out vec4 outNormals;
layout(location = 2) out vec4 outMetallic;
layout(location = 3) out vec4 outRoughness;


void main() {
    vec4 A = texture(albedoTexture,  fragUV);
    vec4 N = texture(normalTexture,  fragUV);
    vec4 M = texture(metallicTexture, fragUV);
    vec4 R = texture(roughnessTexture,fragUV);
    
    outColor = A; 
    outNormals = N;
    outMetallic = M;
    outRoughness = R;
}

