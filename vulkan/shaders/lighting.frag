#version 450

// UBO containing inverse view and inverse projection matrices
layout(set = 0, binding = 1) uniform InverseUBO {
    mat4 invView;
    mat4 invProj;
} invUbo;

layout(input_attachment_index = 0, set = 0, binding = 2) uniform subpassInput albedoInput;
layout(input_attachment_index = 1, set = 0, binding = 3) uniform subpassInput gNormal;
layout(input_attachment_index = 2, set = 0, binding = 4) uniform subpassInput gMetallic;
layout(input_attachment_index = 3, set = 0, binding = 5) uniform subpassInput gRoughness;
layout(input_attachment_index = 4, set = 0, binding = 6) uniform subpassInput depthInput;

layout(location = 0) out vec4 outFinalColor;

// Reconstruct world-space position from normalized depth
vec3 reconstructWorldPos(vec2 uv, float depthN)
{
    vec4 clipPos = vec4(uv * 2.0 - 1.0, depthN * 2.0 - 1.0, 1.0);
    vec4 viewPos = invUbo.invProj * clipPos;
    viewPos       = viewPos / viewPos.w;
    vec4 worldPos = invUbo.invView * viewPos;
    return worldPos.xyz;
}

void main()
{
    // Hardcoded screen size: 800 x 500
    vec2 screenSize = vec2(800.0, 500.0);

    vec2 uv = gl_FragCoord.xy / screenSize;

    float depthN = subpassLoad(depthInput).r;

    vec3 worldPos = reconstructWorldPos(uv, depthN);

    vec4 gbVal = subpassLoad(albedoInput);
    vec3 albedo = gbVal.xyz;

    // Simple diffuse lighting
    vec3 lightPos   = vec3(0.0, 10.0, 0.0);
    vec3 lightColor = vec3(1.0, 1.0, 1.0);
    vec3 N = normalize(vec3(0.0, 1.0, 0.0));
    vec3 L = normalize(lightPos - worldPos);
    float diff = max(dot(N, L), 0.0);
    vec3 diffuse = diff * lightColor * albedo;

    outFinalColor = vec4(diffuse, 1.0);
    outFinalColor = subpassLoad(albedoInput);
}
