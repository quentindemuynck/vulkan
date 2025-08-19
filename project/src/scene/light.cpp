#include "light.h"
#include "scene.h"
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include "glm/gtx/compatibility.hpp"
#include <glm/gtx/norm.hpp>


static_assert(sizeof(QVR::scene::DirectionalLightGPU) % 16 == 0);
static_assert(sizeof(QVR::scene::PointLightGPU) % 16 == 0);

QVR::scene::LightMatrices QVR::scene::computeDirectionalLightMatrices(const AABB& sceneAABB,
	const glm::vec3& lightDirWorld, float paddingWorld, int shadowMapRes, bool stabilize)
{
    LightMatrices out{};

	glm::vec3 corners[8];
	getAABBCorners(sceneAABB, corners);

    glm::vec3 dir = glm::normalize(lightDirWorld);
    if (!glm::all(glm::isfinite(dir)) || glm::length2(dir) < 1e-12f) 
    {
        dir = glm::vec3(0.0f, -1.0f, 0.0f);
    }

    const glm::vec3 aabbCenter = 0.5f * (sceneAABB.min + sceneAABB.max);

    glm::vec3 up = glm::vec3(0, 0, 1);
    if (abs(dot(up, dir)) > 0.99f)  // almost parallel
        up = glm::vec3(0, 1, 0);    // pick x-axis instead


    //CENTER
    const glm::vec3 eye = aabbCenter;
    const glm::vec3 target = aabbCenter + dir;

    const glm::mat4 lightView = glm::lookAt(eye, target, up);

    //TRANSFORM CORNERS TO LIGHTVIEW
    float minX = std::numeric_limits<float>::infinity();
    float minY = std::numeric_limits<float>::infinity();
    float minZ = std::numeric_limits<float>::infinity();
    float maxX = -std::numeric_limits<float>::infinity();
    float maxY = -std::numeric_limits<float>::infinity();
    float maxZ = -std::numeric_limits<float>::infinity();

    for (int i = 0; i < 8; ++i) {
        glm::vec4 v = lightView * glm::vec4(corners[i], 1.0f);
        minX = std::min(minX, v.x); maxX = std::max(maxX, v.x);
        minY = std::min(minY, v.y); maxY = std::max(maxY, v.y);
        minZ = std::min(minZ, v.z); maxZ = std::max(maxZ, v.z);
    }

    float nearPlane = -maxZ; 
    float farPlane = -minZ;

    const glm::mat4 lightProj = glm::orthoZO(minX, maxX, minY, maxY, nearPlane, farPlane);

    out.view = lightView;
    out.proj = lightProj;
    out.viewProj = lightProj * lightView;

    return out;
}

