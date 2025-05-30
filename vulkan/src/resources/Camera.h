// Camera.h
#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "Window.h"
#include "GLFW/glfw3.h"

namespace QVR {
    enum class Camera_Movement { FORWARD, BACKWARD, LEFT, RIGHT };

    class Camera {
    public:
        Camera(
            float speed = 2.5f,
            float sens = 0.1f,
            float zoom = 45.0f,
            glm::vec3 position = glm::vec3(0.0f, 0.0f, 3.0f),
            glm::vec3 up = glm::vec3(0.0f, 0.0f, 1.0f),
            float yaw = -90.0f,
            float pitch = 0.0f
        );

        glm::mat4 GetViewMatrix() const;
        glm::mat4 GetProjectionMatrix(float aspectRatio) const;

        // Handles keyboard, mouse, and scroll input internally
        void ProcessInput(Window* window, float dt);
        void LookAt(const glm::vec3& target);


    private:
        // Camera attributes
        glm::vec3 m_Position;
        glm::vec3 m_Front;
        glm::vec3 m_Up;
        glm::vec3 m_Right;
        glm::vec3 m_WorldUp;

        // Euler angles
        float m_Yaw;
        float m_Pitch;

        // Options
        float m_MovementSpeed;
        float m_MouseSensitivity;
        float m_Zoom;

        // Internal state for mouse handling
        bool m_Initialised;
        bool m_FirstMouse;
        float m_LastX;
        float m_LastY;

        // Core processing functions
        void ProcessKeyboard(Camera_Movement direction, float deltaTime);
        void ProcessMouseMovement(float xoffset, float yoffset, bool constrainPitch = true);
        void ProcessMouseScroll(float yoffset);
        void updateCameraVectors();

        // GLFW callbacks (forwarded to instance)
        static void MouseCallback(GLFWwindow* window, double xpos, double ypos);
        static void ScrollCallback(GLFWwindow* window, double xoffset, double yoffset);
    };
}