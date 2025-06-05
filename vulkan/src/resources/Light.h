#pragma once


#include <glm/glm.hpp>

/// What kind of light this is.
enum class LightType
{
    Directional,
    Point
};


struct Light
{
    LightType   type;
    glm::vec3   color;
    glm::vec3   direction;
    float       illuminance;
  
    //OMNI
    glm::vec3   position;
    float       intensity;
    float       range;



    Light();

    static Light CreateDirectional(
        const glm::vec3& dirWS,
        const glm::vec3& rgbColor,
        float            illuminance_lux = 10000.0f);

    static Light CreatePoint(
        const glm::vec3& posWS,
        const glm::vec3& rgbColor,
        float            cdIntensity,
        float            rangeM);

    float ComputePointAttenuation(float distance) const;

    float ComputeDirectionalIrradiance(const glm::vec3& surfaceNormal_ws) const;
};
