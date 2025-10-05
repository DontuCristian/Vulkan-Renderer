#include "Camera.h"  
#include <glm/gtc/matrix_transform.hpp>  
#include <glm/gtc/quaternion.hpp>  
#include <algorithm>


vkr::Camera::Camera(float x, float y, float z)  
    : m_Position(x, y, z)  
{  
}

vkr::Camera::Camera(const glm::vec3& pos)  
    : m_Position(pos)  
{  
}

vkr::Camera::Camera(glm::vec3&& pos)  
    : m_Position(std::move(pos))  
{  
}

void vkr::Camera::Update(float deltaTime)  
{  
    glm::mat4 cameraRotation = RotationMatrix();  
    m_Position += glm::vec3(cameraRotation * glm::vec4(m_Velocity * 0.5f, 0.f)) * deltaTime;  

	m_Velocity = glm::vec3(0.f);  // Reset velocity after applying movement

    m_Fov += m_ZoomAmmount * deltaTime;
    //Clamp FOV between 20 and 180 degrees;
    m_Fov = std::clamp(m_Fov, glm::radians(15.f), glm::radians(120.f));
    m_ZoomAmmount = 0.f;
}  

void vkr::Camera::MoveCamera(const glm::vec3& direction)  
{  
    m_Velocity += direction * m_Speed;  
}  

void vkr::Camera::RotateCamera(float deltaYaw, float deltaPitch)
{
    m_Yaw += deltaYaw;
    m_Pitch += deltaPitch;

    // Clamp pitch to avoid gimbal lock   
	m_Pitch = glm::clamp(m_Pitch, -glm::half_pi<float>(), glm::half_pi<float>());

}

void vkr::Camera::Zoom(float ammount, bool in)  
{  
    if (in)
    {
        m_ZoomAmmount = -ammount;  // Zoom in
    }
    else
    {
        m_ZoomAmmount = ammount;  // Zoom out
    }
}

glm::mat4 vkr::Camera::ViewMatrix() const
{  
    glm::mat4 cameraTranslation = glm::translate(glm::mat4(1.f), m_Position);  
    glm::mat4 cameraRotation = RotationMatrix();  
    return glm::inverse(cameraTranslation * cameraRotation);  
} 

glm::mat4 vkr::Camera::ProjMatrix(float aspectRatio) const
{ 
	return glm::perspective(m_Fov, aspectRatio, m_NearPlane, m_FarPlane);
}

glm::mat4 vkr::Camera::RotationMatrix() const
{  
    glm::quat pitchRotation = glm::angleAxis(m_Pitch, glm::vec3{ 1.f, 0.f, 0.f });  
    glm::quat yawRotation = glm::angleAxis(m_Yaw, glm::vec3{ 0.f, -1.f, 0.f });  

    return glm::mat4_cast(yawRotation) * glm::mat4_cast(pitchRotation);  
}

