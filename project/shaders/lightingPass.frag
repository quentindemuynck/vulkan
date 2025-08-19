#version 450
#extension GL_KHR_vulkan_glsl : enable

// STRUCTS
struct DirectionalLightGPU 
{
    vec3  color;     float intensity;
    vec3  direction; float _padDir; 
    mat4 viewProj;
};

struct PointLightGPU 
{
    vec3  color;     float intensity;
    vec3  position;  float range;
    float invRange;  vec2 _pad;     
};

layout(set = 0, binding = 0) uniform InvViewProjUBO {
    mat4 invViewProjection; 
} uInvViewProj;

layout(set = 0, binding = 1) uniform CameraUBO {
    vec3 cameraPosition;    
} uCamera;

// G-buffer
layout(set = 0, binding = 2) uniform sampler2D albedoInput;    
layout(set = 0, binding = 3) uniform sampler2D normalInput;    
layout(set = 0, binding = 4) uniform sampler2D roughnessInput; 
layout(set = 0, binding = 5) uniform sampler2D metallicInput;  
layout(set = 0, binding = 6) uniform sampler2D depthInput;     

// Light
layout(std140, set=0, binding= 7 ) uniform LightCounts {
    uint dirCount;
    uint pointCount;
    uint _pad0;
    uint _pad1;
} uLightCount;

layout(std430, set=0, binding=8) readonly buffer directionBuffer { DirectionalLightGPU dir[]; };
layout(std430, set=0, binding=9) readonly buffer pointBuffer     { PointLightGPU       point[]; };
layout(set = 0, binding = 10) uniform samplerCube uEnvironment;
layout(set = 0, binding = 11) uniform samplerCube uPrefilteredIrradiance;
layout(set = 0, binding = 12) uniform sampler2D uShadowMap;




// IO
layout(location = 0) in vec2 vUV;
layout(location = 0) out vec4 outHdr;

// Helpers
vec3 reconstructWorldPos(vec2 uv, float depth01)
{
    vec4 clip = vec4(uv * 2.0 - 1.0, depth01, 1.0);
    vec4 wpos = uInvViewProj.invViewProjection * clip;
    return wpos.xyz / wpos.w;
}

vec3 decodeWorldNormal(vec3 enc)
{
    return normalize(enc * 2.0 - 1.0);
}

vec3 fresnelSchlick(float cosTheta, vec3 F0)
{
    return F0 + (1.0 - F0) * pow(1.0 - cosTheta, 5.0);
}

float D_GGX(float NoH, float alpha)
{
    float a2 = alpha * alpha;
    float denom = (NoH * a2 - NoH) * NoH + 1.0;
    return a2 / (3.14159265 * denom * denom);
}

float V_SmithGGX(float NoV, float NoL, float alpha)
{
    float k = (alpha + 1.0);
    k = (k * k) / 8.0; 
    float gv = NoV / (NoV * (1.0 - k) + k);
    float gl = NoL / (NoL * (1.0 - k) + k);
    return gv * gl;
}

vec3 worldDirFromUV(vec2 uv)
{
    vec4 clip = vec4(uv * 2.0 - 1.0, 1.0, 1.0);            
    vec4 wpos = uInvViewProj.invViewProjection * clip;     
    vec3 farPosWS = wpos.xyz / wpos.w;
    return normalize(farPosWS - uCamera.cameraPosition);   
}


vec3 worldDirFromNDC(vec2 ndcXY, float depth)
{
    // clip-space position (z = depth; for standard non-linear depth this works
    // because invViewProj will unproject correctly from clip)
    vec4 clip = vec4(ndcXY, depth, 1.0);
    vec4 world = uInvViewProj.invViewProjection * clip;
    world.xyz /= world.w;
    return normalize(world.xyz - uCamera.cameraPosition);
}


vec3 worldToEnvDir(vec3 dWS)
{
    return normalize(vec3(dWS.x,  dWS.z , dWS.y));
}


float shadowCompare(vec3 worldPosition, DirectionalLightGPU light)
{
    // World
    vec4 clip = light.viewProj * vec4(worldPosition, 1.0);
    vec3 ndc = clip.xyz / max(clip.w, 1e-6);
    vec2 shadowUV = ndc.xy * 0.5 + 0.5;

    float shadowDepth = texture(uShadowMap, shadowUV).r;
    return (ndc.z <= shadowDepth) ? 1.0 : 0.0;
}

void main()
{
    

    // Fetch G-buffer values
    vec3  albedo     = texture(albedoInput,    vUV).rgb;
    vec3  encNormal  = texture(normalInput,    vUV).rgb;
    float roughness  = texture(roughnessInput, vUV).r;
    float metallic   = texture(metallicInput,  vUV).r;

    ivec2 pixelCoord = ivec2(vUV * textureSize(depthInput, 0));
    float depth01 = texelFetch(depthInput, pixelCoord, 0).r;

    // Decode normal and reconstruct world position
    vec3 normal = decodeWorldNormal(encNormal);
    vec3 worldPosition = reconstructWorldPos(vUV, depth01);
    vec3 viewDirection = normalize(uCamera.cameraPosition - worldPosition);

    // Clamp roughness
    roughness = clamp(roughness, 0.045, 1.0);  
    float alpha = roughness * roughness;           

    // Base reflectivity
    vec3 baseReflectivity = mix(vec3(0.04), albedo, metallic);

    vec3 totalLighting = vec3(0.0);


     //env
    if (depth01 >= 0.9999) 
    {          
    vec2 ndc = vUV * 2.0 - 1.0;
    vec3 dir = worldDirFromNDC(ndc, 1.0);

    dir = worldToEnvDir(dir);

    vec3 sky = texture(uEnvironment, dir).rgb;
    outHdr = vec4(sky, 1.0);
    return;
    }

    // Directional Lights
    for (uint i = 0u; i < uLightCount.dirCount; ++i)
    {
        DirectionalLightGPU light = dir[i];

        vec3 lightDirection = normalize(-light.direction); // from surface to light
        vec3 halfVector = normalize(viewDirection + lightDirection);

        float NoV = max(dot(normal, viewDirection), 0.0);
        float NoL = max(dot(normal, lightDirection), 0.0);
        float NoH = max(dot(normal, halfVector), 0.0);
        float VoH = max(dot(viewDirection, halfVector), 0.0);

        if (NoL > 0.0)
        {
            // Fresnel
            vec3 F = fresnelSchlick(VoH, baseReflectivity);
            // Microfacet terms
            float D = D_GGX(NoH, alpha);
            float V = V_SmithGGX(NoV, NoL, alpha);

            vec3 numerator = D * V * F;
            float denom = 4.0 * max(NoV * NoL, 0.001);
            vec3 specular = numerator / denom;

            vec3 kS = F;
            vec3 kD = (vec3(1.0) - kS) * (1.0 - metallic);

            vec3 radiance = light.color * light.intensity;
            float shadow = shadowCompare(worldPosition, light);

            totalLighting += shadow * (kD * albedo / 3.14159265 + specular) * radiance * NoL;

        }
    }

    // Point Lights
    for (uint i = 0u; i < uLightCount.pointCount; ++i)
    {
        PointLightGPU light = point[i];

        vec3 toLight = light.position - worldPosition;
        float distance = length(toLight);
        vec3 lightDirection = toLight / max(distance, 1e-4);
        vec3 halfVector = normalize(viewDirection + lightDirection);

        float NoV = max(dot(normal, viewDirection), 0.0);
        float NoL = max(dot(normal, lightDirection), 0.0);
        float NoH = max(dot(normal, halfVector), 0.0);
        float VoH = max(dot(viewDirection, halfVector), 0.0);

        if (NoL > 0.0)
        {
            // Fresnel
            vec3 F = fresnelSchlick(VoH, baseReflectivity);
            // Microfacet terms
            float D = D_GGX(NoH, alpha);
            float V = V_SmithGGX(NoV, NoL, alpha);

            vec3 numerator = D * V * F;
            float denom = 4.0 * max(NoV * NoL, 0.001);
            vec3 specular = numerator / denom;

            vec3 kS = F;
            vec3 kD = (vec3(1.0) - kS) * (1.0 - metallic);

            // Inverse-square attenuation
            float attenuation = 1.0 / max(distance * distance, 1e-4);

            vec3 radiance = light.color * light.intensity * attenuation;

            totalLighting += (kD * albedo / 3.14159265 + specular) * radiance * NoL;
        }
    }

   vec3 N   = normal;
   vec3 V   = viewDirection;
   float NoV = max(dot(N, V), 0.0);
   
   vec3 envN = worldToEnvDir(N);
   
   vec3 diffuseIrradiance = texture(uPrefilteredIrradiance, envN).rgb;
   
   // Fresnel at view angle 
   vec3 F  = fresnelSchlick(NoV, baseReflectivity);
   vec3 kS = F;
   vec3 kD = (vec3(1.0) - kS) * (1.0 - metallic);
   
   vec3 diffuseIBL  = diffuseIrradiance * albedo;
   const float exposureCompensation = 1.0;

   totalLighting += kD * diffuseIBL * exposureCompensation;

   outHdr = vec4(totalLighting, 1.0);
}
