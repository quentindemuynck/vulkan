#include "camera.h"

#include <iostream>
#include <glm/gtx/euler_angles.hpp>
#include <glm/gtx/norm.hpp>
#include "input.h"
#include "scene.h"

namespace QVR
{
	Camera::Camera(glm::vec3 position,
		glm::vec3 rotation,
		float near,
		float far,
		float aspect,
		float movespeed,
		float rotateSpeed)
		: m_position(position),
		m_rotation(rotation),
		m_near(near),
		m_far(far),
		m_aspectRatio(aspect),
		m_moveSpeed(movespeed),
		m_rotateSpeed(rotateSpeed)
	{
	}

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

	void Camera::update(float dt)
	{
        using QVR::Input;

		// toggle boosting with shift key
        if (Input::wasKeyPressed(GLFW_KEY_LEFT_SHIFT) || Input::wasKeyPressed(GLFW_KEY_RIGHT_SHIFT))
        {
            m_isBoosting = !m_isBoosting;
        }

        //Look
        if (Input::isCursorLocked())
        {
            glm::vec2 md = Input::getMouseDelta();
            m_rotation.y -= md.x * m_rotateSpeed;   
            m_rotation.x -= md.y * m_rotateSpeed;   

            m_rotation.x = glm::clamp(m_rotation.x, -89.9f, 89.9f);
            m_rotation.y = glm::mod(m_rotation.y, 360.0f);
        }

        const float pitch = glm::radians(m_rotation.x);
        const float yaw = glm::radians(m_rotation.y);

        glm::vec3 forward = glm::normalize(glm::vec3(
            std::cos(pitch) * std::cos(yaw),
            std::cos(pitch) * std::sin(yaw),
            std::sin(pitch)
        ));

        const glm::vec3 worldUp(0.0f, 0.0f, 1.0f);
        glm::vec3 right = glm::normalize(glm::cross(forward, worldUp));
        glm::vec3 up = glm::normalize(glm::cross(forward, right));


        float speed = m_moveSpeed * (m_isBoosting ? BOOST_MULTIPLIER : 1.0f);
        glm::vec3 vel(0.0f);

        if (Input::isKeyDown(GLFW_KEY_W ) || Input::isKeyDown(GLFW_KEY_UP)) vel += forward;
        if (Input::isKeyDown(GLFW_KEY_S) || Input::isKeyDown(GLFW_KEY_DOWN)) vel -= forward;
        if (Input::isKeyDown(GLFW_KEY_D) || Input::isKeyDown(GLFW_KEY_RIGHT)) vel += right;
        if (Input::isKeyDown(GLFW_KEY_A) || Input::isKeyDown(GLFW_KEY_LEFT)) vel -= right;
        if (Input::isKeyDown(GLFW_KEY_E)) vel += up;   
        if (Input::isKeyDown(GLFW_KEY_Q)) vel -= up;

        if (glm::length2(vel) > 0.0f)
        {
            vel = glm::normalize(vel) * speed * dt;
            m_position += vel;
        }

        // Debug position
		if (Input::wasKeyPressed(GLFW_KEY_P))
		{
			std::cout << "Camera Position: " << m_position.x << ", " << m_position.y << ", " << m_position.z << std::endl;
			std::cout << "Camera Rotation: " << m_rotation.x << ", " << m_rotation.y << ", " << m_rotation.z << std::endl;
		}
    }
}
