#include "camera.h"
#include <glm/gtx/euler_angles.hpp>
#include <glm/gtx/norm.hpp>

namespace QVR
{
	void Camera::lookAt(glm::vec3 target)
	{
            glm::vec3 dir = target - m_position;
            if (glm::length2(dir) < 1e-10f) return;

            glm::vec3 up = m_up;
            if (glm::abs(glm::dot(glm::normalize(dir), glm::normalize(up))) > 0.999f)
                up = glm::vec3(0.0f, 1.0f, 0.0f);

            glm::mat4 view = glm::lookAt(m_position, target, up);

            float rx, ry, rz;          
            glm::extractEulerAngleXYZ(view, rx, ry, rz); 
            m_rotation = glm::degrees(glm::vec3(rx, ry, rz));
	}
}
