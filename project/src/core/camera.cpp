#include "camera.h"
#include <glm/gtx/euler_angles.hpp>
#include <glm/gtx/norm.hpp>

namespace QVR
{
	void Camera::lookAt(glm::vec3 target)
	{
        glm::vec3 dir = target - m_position;
        if (glm::length2(dir) < 1e-10f) return;

        dir = glm::normalize(dir);
        float pitch = std::asin(glm::clamp(dir.z, -1.0f, 1.0f));            
        float yaw = std::atan2(dir.y, dir.x);                              

        m_rotation.x = glm::degrees(pitch); 
        m_rotation.y = glm::mod(glm::degrees(yaw) + 180.0f, 360.0f);
	}
}
