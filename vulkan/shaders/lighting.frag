#version 450 core

//
// 1) Mirror of C++ LightType:
//
const int LIGHT_TYPE_DIRECTIONAL = 0;
const int LIGHT_TYPE_POINT       = 1;



struct Light {
    int    type;           
   
    float  _pad0[3];       

    vec4   color;          
    vec4   direction;      

    float  illuminance;    
    float  _pad1[3];       

    vec4   position;       

    float  intensity;      
    float  range;          
    float  _pad2[2];       
};

//
// 3) SSBO (readonly) and UBO for light count
//
layout(std430, set = 0, binding = 8) readonly buffer LightBuffer {
    Light lights[];
};



layout(std140, set = 0, binding = 7) uniform LightCount {
    int uNumLights;    
};

//
// 4) Inverse-UBO (for reconstructing world position)
//
layout(set = 0, binding = 1) uniform InverseUBO {
    mat4 invView;
    mat4 invProj;
} invUbo;

//
// 5) G-buffer input attachments (albedo, normals, metallic, roughness, depth):
//
layout(input_attachment_index = 0, set = 0, binding = 2) uniform subpassInput albedoInput;
layout(input_attachment_index = 1, set = 0, binding = 3) uniform subpassInput gNormal;
layout(input_attachment_index = 2, set = 0, binding = 4) uniform subpassInput gMetallic;
layout(input_attachment_index = 3, set = 0, binding = 5) uniform subpassInput gRoughness;
layout(input_attachment_index = 4, set = 0, binding = 6) uniform subpassInput depthInput;

//
// 6) Output
//
layout(location = 0) out vec4 outFinalColor;

//
// 7) Constants and helper functions:
//
const float PI = 3.14159265359;

vec3 reconstructWorldPos(in float depth, in ivec2 fragcoords, in ivec2 resolution, in mat4 invProj, in mat4 invView) {
    vec2 ndc = vec2(
        (float(fragcoords.x) / resolution.x) * 2.0f - 1.0f,
        (float(fragcoords.y) / resolution.y) * 2.0f - 1.0f);
    const vec4 clipPos = vec4(ndc, depth, 1.0f);

    vec4 viewPos = invProj * clipPos;
    viewPos /= viewPos.w;

    vec4 worldPos = invView * viewPos;
    return worldPos.xyz;
}

// Schlick-Fresnel approximation (F returns RGB):
vec3 fresnelSchlick(float cosTheta, vec3 F0)
{
    return F0 + (1.0 - F0) * pow(1.0 - cosTheta, 5.0);
}

// GGX / Trowbridge-Reitz normal distribution:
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

// Geometry (Schlick-GGX) for one direction:
float GeometrySchlickGGX(float NdotV, float roughness)
{
    float r = roughness + 1.0;
    float k = (r * r) / 8.0;

    float nom   = NdotV;
    float denom = NdotV * (1.0 - k) + k;

    return nom / denom;
}

// Smith’s method combining both view and light directions:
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

    
    // 8) Compute screen UV (using actual framebuffer size)

    ivec2 screenSize = ivec2(800.0, 600.0);
    vec2 uv = gl_FragCoord.xy / screenSize;


    // 9) Load depth 
    float depthN = subpassLoad(depthInput).r;
    vec3 worldPos = reconstructWorldPos(depthN, ivec2(gl_FragCoord.xy), screenSize, invUbo.invProj, invUbo.invView);


    // 10) Sample albedo

    vec3 albedo = subpassLoad(albedoInput).rgb;


    // 11) Decode G-buffer normal (packed as [0..1] in albedoInput)

    vec3 N_packed = subpassLoad(gNormal).rgb;
    vec3 N_eye    = normalize(N_packed * 2.0 - 1.0);
    vec3 N_world  = normalize(mat3(invUbo.invView) * N_eye);


    // 12) Sample metallic & roughness

    float roughness = subpassLoad(gRoughness).r;
    float metallic  = subpassLoad(gMetallic).b;


    // 13) Precompute view direction & F₀ (based on metallic)

    vec3 camPos = (invUbo.invView * vec4(0.0, 0.0, 0.0, 1.0)).xyz;
    vec3 V      = normalize(camPos - worldPos);
    float NdotV = max(dot(N_world, V), 0.0);
    vec3  F0    = vec3(0.04);             // non-metal default
    F0 = mix(F0, albedo, metallic);      // if metallic, F₀ = albedo

    //
    // 14) Accumulate lighting here
    //
    vec3 Lo = vec3(0.0);

    for (int i = 0; i < uNumLights; ++i)
    {
        Light L = lights[i];
        vec3  Ldir;         
        vec3  radiance;     

        //
        // 15) Choose between directional vs point
        //
        if (L.type == LIGHT_TYPE_DIRECTIONAL)
        {
            Ldir     = normalize(-L.direction.xyz);
            radiance = L.color.xyz * L.illuminance;
        }
        else // POINT light
        {
            vec3 toLight = L.position.xyz - worldPos;
            float dist = length(toLight);

            if (dist > L.range)
                continue;

            Ldir = normalize(toLight);

            // Inverse-square attenuation:
            float attenuation = 1.0 / (dist * dist + 1.0); // smoother falloff
            radiance = L.color.xyz * L.intensity * attenuation;
        }


        // Compute N.L and skip if backside

        float NdotL = max(dot(N_world, Ldir), 0.0);
        if (NdotL <= 0.0)
            continue;


        // Compute half-vector, microfacet BRDF terms

        vec3 H = normalize(V + Ldir);
        float NDF = DistributionGGX(N_world, H, roughness);
        float G   = GeometrySmith(N_world, V, Ldir, roughness);
        vec3  F    = fresnelSchlick(max(dot(H, V), 0.0), F0);


        // Specular & diffuse weights

        float denom = 4.0 * NdotV * NdotL + 0.0001;
        vec3 specular = (NDF * G * F) / denom;

        vec3 kS = F;                              // specular weight
        vec3 kD = (vec3(1.0) - kS) * (1.0 - metallic);
        vec3 diffuse = albedo / PI;

     
        Lo += (kD * diffuse + specular) * radiance * NdotL;
    }

    outFinalColor = vec4(Lo, 1.0);
}
