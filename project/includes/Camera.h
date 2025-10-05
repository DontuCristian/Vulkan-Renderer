#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#ifndef VK_USE_PLATFORM_WIN32_KHR
	#define VK_USE_PLATFORM_WIN32_KHR
#endif
#ifndef GLFW_INCLUDE_VULKAN
#	define GLFW_INCLUDE_VULKAN
#endif
#include <GLFW/glfw3.h>

namespace vkr 
{

	struct CamConstant
	{
		float Aperture{};
		float ShutterSpeed{};
		float ISO{};
	};

	class Camera
	{
	public:
		Camera(float x, float y, float z);
		Camera(const glm::vec3& pos);
		Camera(glm::vec3&& pos);
		~Camera() = default;

		void Update(float deltaTime);
		void MoveCamera(const glm::vec3& direction);
		void RotateCamera(float deltaYaw, float deltaPitch);

		void Zoom(float ammount, bool inOrOut);
		

		glm::mat4 ViewMatrix() const;
		glm::mat4 ProjMatrix(float apsectRatio) const;

		glm::vec3 Position() const { return m_Position; }

		float Aperture{ 1.4f };
		float ShutterSpeed{ 1.0f / 60.0f };
		float ISO{ 1600.0f };
	private:

		glm::mat4 RotationMatrix() const;

		glm::vec3 m_Position{ 0.f, 15.f, 0.f };
		glm::vec3 m_Velocity{};	

		float m_Yaw{ 0.f };
		float m_Pitch{ 0.f };

		float m_Fov{ glm::radians(90.0f) };
		float m_NearPlane{ 0.1f };
		float m_FarPlane{ 10000.f };

		float m_Speed{ 5.f };
		float m_ZoomAmmount{ 0.f };

	};

}