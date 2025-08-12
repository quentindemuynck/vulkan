#pragma once
#include "glm/ext/matrix_clip_space.hpp"
#include "glm/ext/matrix_transform.hpp"

namespace QVR
{
	class Camera final
	{
	public:
		Camera() = default;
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
			glm::mat4 view = glm::mat4(1.0f);
			view = glm::translate(view, -m_position);
			view = glm::rotate(view, glm::radians(m_rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
			view = glm::rotate(view, glm::radians(m_rotation.z), glm::vec3(0.0f, 1.0f, 0.0f));
			view = glm::rotate(view, glm::radians(m_rotation.y), glm::vec3(0.0f, 0.0f, 1.0f));
			return view;
		}

		glm::mat4 getProjectionMatrix() const
		{
			auto proj = glm::perspective(glm::radians(m_fov),m_aspectRatio , m_near, m_far);
			proj[1][1] *= -1;
			return proj;
		}

		void setFov(float fov) { m_fov = fov; }
		float getFov() const { return m_fov; }
		void setAspectRatio(float aspectRatio) { m_aspectRatio = aspectRatio; }
		float getAspectRatio() const { return m_aspectRatio; }

		void lookAt(glm::vec3 target);



	private:
		glm::vec3 m_position{ 2.0f, 2.0f, 2.0f };
		glm::vec3 m_rotation{ 0.0f, 0.0f, 0.0f };
		glm::vec3 m_up{ 0.0f, 0.0f, 1.0f };

		float m_near{ 1 };
		float m_far{ 1000 };

		float m_fov{ 45.0f };
		float m_aspectRatio{ 16.0f / 9.0f };
	};
}
