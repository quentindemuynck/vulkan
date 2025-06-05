#version 450

layout(input_attachment_index = 0, set = 0, binding = 9) uniform subpassInput hdrInput;
layout(location = 0) out vec4 outColor;

float CalculateEV100FromPhysicalCamera(in float aperture, in float shutterTime, in float ISO)
{
    return log2(pow(aperture, 2) / shutterTime * 100 / ISO);
}

float ConvertEV100ToExposure(in float EV100)
{
    const float maxLuminance = 1.2f * pow(2.f, EV100);
    return 1.f / max(maxLuminance, 0.0001f);
}

float CalculateEV100FromAverageLuminance(in float averageLuminance)
{
    const float K = 12.5f;
    return log2((averageLuminance * 100.0f) / K);
}

#define SUNNY_16
#ifdef SUNNY_16
    float aperture = 5.5f;
    float ISO = 100.0f;
    float shutterSpeed = 1.f / 200.f;
#endif

#ifdef INDOOR
    float aperture = 1.4f;
    float ISO = 1600.0f;
    float shutterSpeed = 1.f / 60.f;
#endif

void main() {
    const float EV100_PhysicalCamera = CalculateEV100FromPhysicalCamera(aperture, shutterSpeed, ISO);
    float exposure = ConvertEV100ToExposure(EV100_PhysicalCamera);

    vec3 hdrColor = subpassLoad(hdrInput).rgb * exposure;
    vec3 mapped = hdrColor / (hdrColor + vec3(1.0));  // Reinhard tone mapping
    mapped = pow(mapped, vec3(1.0 / 2.2));            // Gamma correction

    outColor = vec4(mapped, 1.0);
}
