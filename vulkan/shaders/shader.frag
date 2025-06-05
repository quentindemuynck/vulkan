#version 450

// Inputs from the rasterizer
layout(location = 0) in vec2  fragUV;
layout(location = 1) in vec3  worldTangent;
layout(location = 2) in vec3  worldBitangent;
layout(location = 3) in vec3  worldNormal;   // already normalized in VS

// Texture bindings
layout(set = 1, binding = 0) uniform sampler2D albedoTexture;
layout(set = 1, binding = 1) uniform sampler2D normalTexture;    // tangent-space normal map
layout(set = 1, binding = 2) uniform sampler2D metallicTexture;
layout(set = 1, binding = 3) uniform sampler2D roughnessTexture;

// G-Buffer outputs
layout(location = 0) out vec4 outColor;
layout(location = 1) out vec4 outNormals;    
layout(location = 2) out vec4 outMetallic;
layout(location = 3) out vec4 outRoughness;

void main() {
    // Sample all the material channels:
    vec4 A = texture(albedoTexture,   fragUV);
    vec4 Nsample = texture(normalTexture, fragUV);
    vec4 M = texture(metallicTexture, fragUV);
    vec4 R = texture(roughnessTexture,fragUV);
    
    // Reconstruct the world-space normal from the tangent-space normal map:
    vec3 n_tangent = Nsample.xyz * 2.0 - 1.0;
    //   
    mat3 TBN = mat3(
        normalize(worldTangent),
        normalize(worldBitangent),
        normalize(worldNormal)
    );
    //  Transform into world space:
    vec3 n_world = normalize(TBN * n_tangent);

    // Write out each G-Buffer target:
    outColor    = A;
    outNormals  = vec4(n_world * 0.5 + 0.5, 1.0);
    outMetallic = M;
    outRoughness= R;
}
