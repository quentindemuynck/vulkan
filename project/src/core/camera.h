#pragma once
#include "glm/ext/matrix_clip_space.hpp"
#include "glm/ext/matrix_transform.hpp"

namespace QVR
{
	namespace scene
	{
		struct AABB;
	}
	class Camera final
	{
	public:
		Camera(glm::vec3 position = { 0.0f, 0.0f, 2.0f },
			glm::vec3 rotation = { 0.0f, 0.0f, 0.0f },
			float near = 0.5f,
			float far = 30.0f,
			float aspect = 16.0f / 9.0f,
			float movespeed = 3.0f,
			float rotateSpeed = 0.1f);

		Camera(const Camera&) = delete;
		Camera(Camera&&) = delete;
		Camera& operator=(const Camera&) = delete;
		Camera& operator=(Camera&&) = delete;
		virtual ~Camera() = default;
		void setPosition(const glm::vec3& position) { m_position = position; }
		const glm::vec3& getPosition() const { return m_position; }
		void setRotation(const glm::vec3& rotation) { m_rotation = rotation; }
		const glm::vec3& getRotation() const { return m_rotation; }

		glm::mat4 getViewMatrix() const
		{
			const float pitch = glm::radians(m_rotation.x);
			const float yaw = glm::radians(m_rotation.y);
			const float roll = glm::radians(m_rotation.z);

			glm::vec3 forward = glm::normalize(glm::vec3(
				std::cos(pitch) * std::cos(yaw),
				std::cos(pitch) * std::sin(yaw),
				std::sin(pitch)
			));

			glm::vec3 worldUp = glm::vec3(0, 0, 1);
			glm::vec3 right = glm::normalize(glm::cross(worldUp, forward));
			glm::vec3 up = glm::normalize(glm::cross(forward, right));

			if (m_rotation.z != 0.0f) {
				glm::mat4 R = glm::rotate(glm::mat4(1.0f), roll, forward);
				right = glm::mat3(R) * right;
				up = glm::normalize(glm::cross(forward, right));
			}

			return glm::lookAt(m_position, m_position + forward, up);
		}

		glm::mat4 getProjectionMatrix() const
		{
			auto proj = glm::perspective(glm::radians(m_fov),m_aspectRatio , m_near, m_far);
			proj[1][1] *= -1;
			return proj;
		}

		glm::mat4 getInverseViewProjection() const
		{
			return glm::inverse(getProjectionMatrix() * getViewMatrix());
		}

		glm::mat4 getTestView() const
		{
			return glm::lookAt(glm::vec3(5.0f, 5.0f, 5.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
		}

		

		void setFov(float fov) { m_fov = fov; }
		float getFov() const { return m_fov; }
		void setAspectRatio(float aspectRatio) { m_aspectRatio = aspectRatio; }
		float getAspectRatio() const { return m_aspectRatio; }

		void lookAt(glm::vec3 target);

		void update(float dt);

	private:
		bool m_isBoosting{ false };

		glm::vec3 m_position{ 2.0f, 2.0f, 2.0f };
		glm::vec3 m_rotation{ 0.0f, 0.0f, 0.0f };
		glm::vec3 m_up{ 0.0f, 0.0f, 1.0f };

		float m_near{ 0.01 };
		float m_far{ 10 };

		float m_fov{ 45.0f };
		float m_aspectRatio{ 16.0f / 9.0f };

		const float m_moveSpeed{3.0f};
		const float m_rotateSpeed{ 0.1f };
		const float BOOST_MULTIPLIER{ 2.0f };
	};
}
