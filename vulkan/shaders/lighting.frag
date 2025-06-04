#version 450

layout(set = 0, binding = 1) uniform InverseUBO {
    mat4 invView;
    mat4 invProj;
} invUbo;

// (subpassInput bindings omitted for brevity…)

layout(input_attachment_index = 0, set = 0, binding = 2) uniform subpassInput albedoInput;
layout(input_attachment_index = 1, set = 0, binding = 3) uniform subpassInput gNormal;
layout(input_attachment_index = 2, set = 0, binding = 4) uniform subpassInput gMetallic;
layout(input_attachment_index = 3, set = 0, binding = 5) uniform subpassInput gRoughness;
layout(input_attachment_index = 4, set = 0, binding = 6) uniform subpassInput depthInput;

layout(location = 0) out vec4 outFinalColor;

// (reconstructWorldPos stays the same; not used in pure-diffuse demo, but kept here for completeness)
vec3 reconstructWorldPos(vec2 uv, float depthN)
{
    vec4 clipPos = vec4(uv * 2.0 - 1.0, depthN * 2.0 - 1.0, 1.0);
    vec4 viewPos = invUbo.invProj * clipPos;
    viewPos /= viewPos.w;
    vec4 worldPos = invUbo.invView * viewPos;
    return worldPos.xyz;
}

void main()
{
    // 1) Use the _actual_ framebuffer size (800×600), not a hard-coded 800×500
    vec2 screenSize = vec2(800.0, 600.0);
    vec2 uv = gl_FragCoord.xy / screenSize;

    float depthN = subpassLoad(depthInput).r;

    vec3 worldPos = reconstructWorldPos(uv, depthN);

    // 3) Sample albedo
    vec3 albedo = subpassLoad(albedoInput).rgb;

    // 4) Decode G-buffer normal (view‐space ↔ world‐space)
    vec3 N_packed = subpassLoad(gNormal).rgb;            // [0..1]
    vec3 N_eye    = normalize(N_packed * 2.0 - 1.0);     // [-1..1] in view space
    vec3 N_world  = normalize(mat3(invUbo.invView) * N_eye);

    
    float metallic  = subpassLoad(gMetallic).r;
    float roughness = subpassLoad(gRoughness).r;

    // 6) Compute a simple world-space directional light
    vec3 lightDir   = normalize(vec3(0.577, -0.577, -0.577));
    vec3 lightColor = vec3(1.0);

    // 7) Lambertian diffuse
    float NdotL = max(dot(N_world, lightDir), 0.0);
    vec3 diffuse = albedo * lightColor * NdotL;

    outFinalColor = vec4(diffuse, 1.0);
}
