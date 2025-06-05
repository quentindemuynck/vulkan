#include "Camera.h"
#include <glm/gtx/string_cast.hpp>
#include <iostream>

namespace QVR {
    Camera::Camera(float speed, float sens, float zoom, glm::vec3 position, glm::vec3 up, float yaw, float pitch)
        : m_Front(0.0f, 0.0f, -1.0f),
        m_MovementSpeed(speed),
        m_MouseSensitivity(sens),
        m_Zoom(zoom),
        m_Position(position),
        m_WorldUp(up),
        m_Yaw(yaw),
        m_Pitch(pitch),
        m_Initialised(false),
        m_FirstMouse(true),
        m_LastX(0.0f),
        m_LastY(0.0f)
    {
        updateCameraVectors();
    }

    glm::mat4 Camera::GetViewMatrix() const {
        glm::mat4 view = glm::lookAt(m_Position, m_Position + m_Front, m_Up);

        return view;
    }

    glm::mat4 Camera::GetProjectionMatrix(float aspectRatio) const {
        glm::mat4 proj = glm::perspective(glm::radians(m_Zoom), aspectRatio, 0.1f, 100.0f);
        proj[1][1] *= -1; // Vulkan clip-space correction
        return proj;
    }

    void Camera::ProcessInput(Window* window, float dt) {
        GLFWwindow* win = window->get();

        if (!m_Initialised) {
            glfwSetInputMode(win, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
            glfwSetWindowUserPointer(win, this);
            glfwSetCursorPosCallback(win, MouseCallback);
            glfwSetScrollCallback(win, ScrollCallback);
            double x, y;
            glfwGetCursorPos(win, &x, &y);
            m_LastX = (float)x;
            m_LastY = (float)y;
            m_Initialised = true;
        }

        window->pollEvents();

        // Keyboard movement
        if (glfwGetKey(win, GLFW_KEY_UP) == GLFW_PRESS)
            ProcessKeyboard(Camera_Movement::FORWARD, dt);
        if (glfwGetKey(win, GLFW_KEY_DOWN) == GLFW_PRESS)
            ProcessKeyboard(Camera_Movement::BACKWARD, dt);
        if (glfwGetKey(win, GLFW_KEY_LEFT) == GLFW_PRESS)
            ProcessKeyboard(Camera_Movement::LEFT, dt);
        if (glfwGetKey(win, GLFW_KEY_RIGHT) == GLFW_PRESS)
            ProcessKeyboard(Camera_Movement::RIGHT, dt);
        if (glfwGetKey(win, GLFW_KEY_W) == GLFW_PRESS)
            std::cout << "CameraPos: " << m_Position.x << "," << m_Position.y << "," << m_Position.z << std::endl;
    }

    void Camera::MouseCallback(GLFWwindow* window, double xpos, double ypos) {
        auto cam = reinterpret_cast<Camera*>(glfwGetWindowUserPointer(window));
        if (cam->m_FirstMouse) {
            cam->m_LastX = (float)xpos;
            cam->m_LastY = (float)ypos;
            cam->m_FirstMouse = false;
        }
        float xoff = (float)xpos - cam->m_LastX;
        float yoff = cam->m_LastY - (float)ypos;
        cam->m_LastX = (float)xpos;
        cam->m_LastY = (float)ypos;
        cam->ProcessMouseMovement(xoff, yoff);
    }

    void Camera::ScrollCallback(GLFWwindow* window, double /*xoffset*/, double yoffset) {
        auto cam = reinterpret_cast<Camera*>(glfwGetWindowUserPointer(window));
        cam->ProcessMouseScroll((float)yoffset);
    }

    void Camera::ProcessKeyboard(Camera_Movement dir, float dt) {
        float velocity = m_MovementSpeed * dt;
        if (dir == Camera_Movement::FORWARD)  m_Position += m_Front * velocity;
        if (dir == Camera_Movement::BACKWARD) m_Position -= m_Front * velocity;
        if (dir == Camera_Movement::LEFT)     m_Position -= m_Right * velocity;
        if (dir == Camera_Movement::RIGHT)    m_Position += m_Right * velocity;
    }

    void Camera::ProcessMouseMovement(float xoffset, float yoffset, bool constrainPitch) {
        xoffset *= m_MouseSensitivity;
        yoffset *= m_MouseSensitivity;
        m_Yaw += xoffset;
        m_Pitch += yoffset;
        if (constrainPitch) {
            if (m_Pitch > 89.0f) m_Pitch = 89.0f;
            if (m_Pitch < -89.0f) m_Pitch = -89.0f;
        }
        updateCameraVectors();
    }

    void Camera::ProcessMouseScroll(float yoffset) {
        m_Zoom -= yoffset;
        if (m_Zoom < 1.0f)  m_Zoom = 1.0f;
        if (m_Zoom > 45.0f) m_Zoom = 45.0f;
    }

    void Camera::updateCameraVectors() {
        // 1) build Front in Y-up coords:
        float rYaw = glm::radians(m_Yaw);
        float rPitch = glm::radians(m_Pitch);

        glm::vec3 front;
        front.x = cos(rYaw) * cos(rPitch);
        front.y = sin(rPitch);
        front.z = sin(rYaw) * cos(rPitch);
        m_Front = glm::normalize(front);

        // 2) Right is Front × WorldUp (points to camera's right)
        m_Right = glm::normalize(glm::cross(m_Front, m_WorldUp));

        // 3) Up is Right × Front
        m_Up = glm::normalize(glm::cross(m_Right, m_Front));
    }

    void Camera::LookAt(const glm::vec3& target) {
        glm::vec3 dir = glm::normalize(target - m_Position);
        // pitch is angle above/below the XZ-plane
        m_Pitch = glm::degrees(asin(dir.y));
        // yaw is angle in the XZ-plane from +X toward +Z
        m_Yaw = glm::degrees(atan2(dir.z, dir.x));
        updateCameraVectors();
    }
}
