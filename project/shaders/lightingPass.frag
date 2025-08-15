#version 450
#extension GL_KHR_vulkan_glsl : enable


layout(set = 0, binding = 0) uniform InvViewProjUBO {
    mat4 invViewProjection; 
} uInvViewProj;

layout(set = 0, binding = 1) uniform CameraUBO {
    vec3 cameraPosition;    
} uCamera;

// G-buffer
layout(set = 0, binding = 2) uniform sampler2D albedoInput;     // rgb
layout(set = 0, binding = 3) uniform sampler2D normalInput;     // rgb 
layout(set = 0, binding = 4) uniform sampler2D roughnessInput;  // r
layout(set = 0, binding = 5) uniform sampler2D metallicInput;   // r
layout(set = 0, binding = 6) uniform sampler2D depthInput;      // r 

// IO
layout(location = 0) in vec2 vUV;
layout(location = 0) out vec4 outHdr;

// config
#define DEBUG_NONE          0
#define DEBUG_NORMAL        1
#define DEBUG_VIEWDIR       2

const int DEBUG_MODE = DEBUG_NONE;

// Choose light type:
//#define USE_DIRECTIONAL 1
#define USE_POINT       1


const vec3 DIR_L = normalize(vec3(0.4, 0.2, -1.0)); 
const vec3 DIR_ILLUMINANCE = vec3(1.0);           

const vec3 POINT_POS = vec3(0.0, 0.0, 2.0);        
const vec3 POINT_INTENSITY = vec3(40.0);           
const float POINT_RANGE = 15.0;

// Helpers


vec3 reconstructWorldPos(vec2 uv, float depth01)
{
    vec4 clip = vec4(uv * 2.0 - 1.0, depth01, 1.0);
    vec4 wpos = uInvViewProj.invViewProjection * clip;
    return wpos.xyz / wpos.w;
}

vec3 decodeWorldNormal(vec3 enc)
{
    vec3 n = normalize(enc * 2.0 - 1.0);
    return n;
}

// Simple Fresnel-Schlick
vec3 fresnelSchlick(float cosTheta, vec3 F0)
{
    return F0 + (1.0 - F0) * pow(1.0 - cosTheta, 5.0);
}

// GGX / Trowbridge-Reitz normal distribution
float D_GGX(float NoH, float a)
{
    float a2 = a * a;
    float d = (NoH * a2 - NoH) * NoH + 1.0;
    return a2 / (3.14159265 * d * d);
}

// Schlick-GGX visibility (Smith)
float V_SmithGGX(float NoV, float NoL, float a)
{
    float k = (a + 1.0);
    k = (k * k) / 8.0; 
    float gv = NoV / (NoV * (1.0 - k) + k);
    float gl = NoL / (NoL * (1.0 - k) + k);
    return gv * gl;
}

void main()
{
    vec3  albedo     = texture(albedoInput,    vUV).rgb;
    vec3  encNormal  = texture(normalInput,    vUV).rgb;
    float roughness  = texture(roughnessInput, vUV).r;
    float metallic   = texture(metallicInput,  vUV).r;
    float depth01    = texture(depthInput,     vUV).r;

    // Decode normal
    vec3 N = decodeWorldNormal(encNormal);
    vec3 P = reconstructWorldPos(vUV, depth01);
    vec3 V = normalize(uCamera.cameraPosition - P); // view direction (toward camera)

    // --- Quick debug taps to verify normal & view vector ---
    if (DEBUG_MODE == DEBUG_NORMAL)
    {
        // N in [-1,1] -> visualize in [0,1]
        outHdr = vec4(N * 0.5 + 0.5, 1.0);
        return;
    }
    if (DEBUG_MODE == DEBUG_VIEWDIR)
    {
        outHdr = vec4(normalize(V) * 0.5 + 0.5, 1.0);
        return;
    }

    // PBR params
    roughness = clamp(roughness, 0.045, 1.0);  // avoid singularities
    float a = roughness * roughness;           // perceptual -> alpha
    vec3 F0 = mix(vec3(0.04), albedo, metallic);

    vec3 Lo = vec3(0.0);

#if defined(USE_DIRECTIONAL)
    vec3 L = normalize(-DIR_L); 
    vec3 H = normalize(V + L);

    float NoL = max(dot(N, L), 0.0);
    float NoV = max(dot(N, V), 0.0);
    float NoH = max(dot(N, H), 0.0);
    float VoH = max(dot(V, H), 0.0);

    // Microfacet spec
    float  D = D_GGX(NoH, a);
    float  Vvis = V_SmithGGX(NoV, NoL, a);
    vec3   F = fresnelSchlick(VoH, F0);
    vec3   spec = (D * Vvis) * F;

    // Diffuse (energy-conserving Lambert)
    vec3 kd = (1.0 - F) * (1.0 - metallic);
    vec3 diff = kd * albedo / 3.14159265;

    // Treat DIR_ILLUMINANCE as unit “white” for visibility checks
    vec3 Li = DIR_ILLUMINANCE;
    Lo += (diff + spec) * Li * NoL;

#elif defined(USE_POINT)
    // ----- Hardcoded omni (point) light -----
    vec3 Lw = POINT_POS - P;
    float dist = length(Lw);
    vec3 L = Lw / max(dist, 1e-5);

    // Smooth range falloff (inverse-square with cutoff)
    float attenuation = 1.0 / max(dist * dist, 1e-4);
    attenuation *= clamp(1.0 - (dist / POINT_RANGE), 0.0, 1.0);
    vec3 Li = POINT_INTENSITY * attenuation;

    vec3 H = normalize(V + L);
    float NoL = max(dot(N, L), 0.0);
    float NoV = max(dot(N, V), 0.0);
    float NoH = max(dot(N, H), 0.0);
    float VoH = max(dot(V, H), 0.0);

    float  D = D_GGX(NoH, a);
    float  Vvis = V_SmithGGX(NoV, NoL, a);
    vec3   F = fresnelSchlick(VoH, F0);
    vec3   spec = (D * Vvis) * F;

    vec3 kd = (1.0 - F) * (1.0 - metallic);
    vec3 diff = kd * albedo / 3.14159265;

    Lo += (diff + spec) * Li * NoL;
#endif

    outHdr = vec4(Lo, 1.0);
}
