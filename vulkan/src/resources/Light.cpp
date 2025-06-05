#include "Light.h"
#include <algorithm>  


Light::Light()
    : type(LightType::Point)
    , color(1.0f, 1.0f, 1.0f)
    , direction(0.0f, -1.0f, 0.0f)
    , illuminance(1.0f)
    , position(0.0f, 0.0f, 0.0f)
    , intensity(1000.0f)
    , range(10.0f)
{
}


Light Light::CreateDirectional(
    const glm::vec3& dirWS,
    const glm::vec3& rgbColor,
    float            illuminance_lux)
{
    Light L;
    L.type = LightType::Directional;
    L.color = rgbColor;
    L.direction = glm::normalize(dirWS);
    L.illuminance = illuminance_lux;
    
    L.position = glm::vec3(0.0f);
    L.intensity = 0.0f;
    L.range = 0.0f;
    return L;
}


Light Light::CreatePoint(
    const glm::vec3& posWS,
    const glm::vec3& rgbColor,
    float            cdIntensity,
    float            rangeM)
{
    Light L;
    L.type = LightType::Point;
    L.color = rgbColor;
    L.position = posWS;
    L.intensity = cdIntensity;
    L.range = std::max(rangeM, 0.001f);

    L.direction = glm::vec3(0.0f);
    L.illuminance = 0.0f;
    return L;
}

float Light::ComputePointAttenuation(float distance) const
{
    if (type != LightType::Point)
        return 0.0f;

    if (distance <= 0.0f)
        return 1.0f; 

    if (distance >= range)
        return 0.0f;

    float att = 1.0f / (distance * distance);
    return att;
}

float Light::ComputeDirectionalIrradiance(const glm::vec3& surfaceNormal_ws) const
{
    if (type != LightType::Directional)
        return 0.0f;

    float NdotL = glm::dot(surfaceNormal_ws, -direction);
    return std::max(NdotL, 0.0f) * illuminance;
}
