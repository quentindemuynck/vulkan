#version 450
#extension GL_KHR_vulkan_glsl : enable

layout(location = 0) in vec2 vUV;
layout(location = 0) out vec4 outColor;

layout(set = 0, binding = 0) uniform sampler2D hdrInput;

// Tone mapping functions
vec3 ACESFilmToneMapping(in vec3 color)
{
    const float a = 2.51f;
    const float b = 0.03f;
    const float c = 2.43f;
    const float d = 0.59f;
    const float e = 0.14f;
    return clamp((color * (a * color + b)) /
                 (color * (c * color + d) + e), 0.f, 1.f);
}

vec3 ReinhardToneMapping(in vec3 color)
{
    return color / (color + vec3(1.f));
}

vec3 Uncharted2ToneMappingCurve(in vec3 color)
{
    const float a = 0.15f;
    const float b = 0.50f;
    const float c = 0.10f;
    const float d = 0.20f;
    const float e = 0.02f;
    const float f = 0.30f;
    return ((color * (a * color + c * b) + d * e) /
            (color * (a * color + b) + d * f)) - e / f;
}

vec3 Uncharted2ToneMapping(in vec3 color)
{
    float W = 11.2f;
    vec3 curveW = Uncharted2ToneMappingCurve(vec3(W));
    float whiteScale = 1.0f / curveW.r;
    return clamp(Uncharted2ToneMappingCurve(color) * whiteScale, 0.f, 1.f);
}

// Exposure helpers
float CalculateEV100FromPhysicalCamera(in float aperture, in float shutterTime, in float ISO)
{
    return log2(pow(aperture, 2) / shutterTime * 100.0 / ISO);
}

float ConvertEV100ToExposure(in float EV100)
{
    float maxLuminance = 1.2f * pow(2.0f, EV100);
    return 1.0f / max(maxLuminance, 0.0001f);
}

float CalculateEV100FromAverageLuminance(in float averageLuminance)
{
    const float K = 12.5f;
    return log2((averageLuminance * 100.0f) / K);
}



// If no setup is chosen, default to SUNNY_16
#if !defined(SUNNY_16) && !defined(INDOOR)
    #define SUNNY_16
#endif

// #define USE_HARDCODED_EV

#define INDOOR

//#define Uncharted2ToneMapping
//#define ReinhardToneMapping
#define ACESFilmToneMapping


void main()
{
    float aperture;
    float ISO;
    float shutterTime;

    #ifdef SUNNY_16
        aperture    = 5.0f;
        ISO         = 100.0f;
        shutterTime = 1.0f / 200.0f;
    #endif

    #ifdef INDOOR
        aperture    = 1.4f;
        ISO         = 1600.0f;
        shutterTime = 1.0f / 60.0f;
    #endif

    // Pick EV source
    float currentEV;
    #ifdef USE_HARDCODED_EV
        currentEV = 1.0f;                
    #else
        currentEV = CalculateEV100FromPhysicalCamera(aperture, shutterTime, ISO);
    #endif

    float exposure = ConvertEV100ToExposure(currentEV);


    vec3 hdrColor = texture(hdrInput, vUV).rgb;
    vec3 mapped;

    mapped   = ACESFilmToneMapping(hdrColor * exposure);

    #ifdef Uncharted2ToneMapping
    mapped = Uncharted2ToneMapping(hdrColor * exposure);
    #elifdef ReinhardToneMapping
    mapped = ReinhardToneMapping(hdrColor * exposure);
    #endif


    outColor = vec4(mapped, 1.0);
}
