#pragma once


#include <glm/glm.hpp>

/// What kind of light this is.
enum class LightType : int
{
    Directional,
    Point
};


struct alignas(16) Light
{
    LightType   type;
    float _pad0[3];

    glm::vec4   color;
    glm::vec4   direction;
    float       illuminance;
    float _pad1[3];

    //OMNI
    glm::vec4   position;
    float       intensity;
    float       range;
    float    _pad[2];

};
