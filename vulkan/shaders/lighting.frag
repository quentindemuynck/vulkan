#version 450

layout(set = 0, binding = 1) uniform InverseUBO {
    mat4 invView;
    mat4 invProj;
} invUbo;

// Input attachments from the G-buffer
layout(input_attachment_index = 0, set = 0, binding = 2) uniform subpassInput albedoInput;
layout(input_attachment_index = 1, set = 0, binding = 3) uniform subpassInput gNormal;
layout(input_attachment_index = 2, set = 0, binding = 4) uniform subpassInput gMetallic;
layout(input_attachment_index = 3, set = 0, binding = 5) uniform subpassInput gRoughness;
layout(input_attachment_index = 4, set = 0, binding = 6) uniform subpassInput depthInput;

layout(location = 0) out vec4 outFinalColor;

const float PI = 3.14159265359;

// Reconstruct world‐space position from depth and UV:
vec3 reconstructWorldPos(vec2 uv, float depthN)
{
    vec4 clipPos = vec4(uv * 2.0 - 1.0, depthN * 2.0 - 1.0, 1.0);
    vec4 viewPos = invUbo.invProj * clipPos;
    viewPos /= viewPos.w;
    vec4 worldPos = invUbo.invView * viewPos;
    return worldPos.xyz;
}

// Schlick‐Fresnel approximation (returns RGB because F0 may be colored if metal)
vec3 fresnelSchlick(float cosTheta, vec3 F0)
{
    return F0 + (1.0 - F0) * pow(1.0 - cosTheta, 5.0);
}

// GGX / Trowbridge‐Reitz normal distribution function
float DistributionGGX(vec3 N, vec3 H, float roughness)
{
    float a      = roughness * roughness;
    float a2     = a * a;
    float NdotH  = max(dot(N, H), 0.0);
    float NdotH2 = NdotH * NdotH;

    float nom   = a2;
    float denom = (NdotH2 * (a2 - 1.0) + 1.0);
    denom = PI * denom * denom;

    return nom / denom;
}

// Geometry term (Schlick‐GGX) for a single direction
float GeometrySchlickGGX(float NdotV, float roughness)
{
    float r = roughness + 1.0;
    float k = (r * r) / 8.0;

    float nom   = NdotV;
    float denom = NdotV * (1.0 - k) + k;

    return nom / denom;
}

// Smith’s method: combines geometry shadowing for both view and light directions
float GeometrySmith(vec3 N, vec3 V, vec3 L, float roughness)
{
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    float ggx2  = GeometrySchlickGGX(NdotV, roughness);
    float ggx1  = GeometrySchlickGGX(NdotL, roughness);
    return ggx1 * ggx2;
}

void main()
{
     ivec2 pixCoord = ivec2(gl_FragCoord.xy);
     
    // 1) Use the actual framebuffer size (e.g., 800×600) for UV
    vec2 screenSize = vec2(800.0, 600.0);
    vec2 uv = gl_FragCoord.xy / screenSize;

    // 2) Load depth, reconstruct world‐space position
    float depthN = subpassLoad(depthInput).r;
    vec3 worldPos = reconstructWorldPos(uv, depthN);

    // 3) Sample albedo
    vec3 albedo = subpassLoad(albedoInput).rgb;

    // 4) Decode G‐buffer normal
    vec3 N_packed = subpassLoad(gNormal).rgb;
    vec3 N_eye    = normalize(N_packed * 2.0 - 1.0);
    vec3 N_world  = normalize(mat3(invUbo.invView) * N_eye);

    // 5) Load metallic & roughness
    float roughness = subpassLoad(gRoughness).r;
    float metallic  = subpassLoad(gMetallic).b;

    // 6) Light setup
    vec3 lightDir   = normalize(vec3(0.577, -0.577, -0.577));
    vec3 lightColor = vec3(1.0);

    // 7) Compute N·L
    float NdotL = max(dot(N_world, lightDir), 0.0);

    // 8) Compute view direction in world‐space
    vec3 camPos = (invUbo.invView * vec4(0.0, 0.0, 0.0, 1.0)).xyz;
    vec3 V = normalize(camPos - worldPos);
    float NdotV = max(dot(N_world, V), 0.0);

    // 9) Compute F₀ based on metalness
    vec3 F0 = vec3(0.04);
    F0 = mix(F0, albedo, metallic);

    // 10) Compute the halfway vector
    vec3 H = normalize(V + lightDir);

    // 11) Compute the Cook‐Torrance BRDF terms
    float NDF = DistributionGGX(N_world, H, roughness);
    float G   = GeometrySmith(N_world, V, lightDir, roughness);
    vec3 F    = fresnelSchlick(max(dot(H, V), 0.0), F0);

    // 12) kS (specular) and kD (diffuse) factors
    vec3 kS = F;
    vec3 kD = (vec3(1.0) - kS) * (1.0 - metallic);

    // 13) Specular numerator / denominator
    float denom = 4.0 * NdotV * NdotL + 0.0001;
    vec3 specular = (NDF * G * F) / denom;

    // 14) Lambertian diffuse
    vec3 diffuse = (albedo / PI);

    // 15) Combine diffuse + specular, multiply by radianc
    vec3 radiance = lightColor; 
    vec3 Lo = (kD * diffuse + specular) * radiance * NdotL;

    vec3 color = Lo;

    // 17) Apply simple tone mapping
    color = color / (color + vec3(1.0));
    color = pow(color, vec3(1.0 / 2.2));

    outFinalColor = vec4(color, 1.0);
}
