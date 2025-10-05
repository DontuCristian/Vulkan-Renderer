#pragma once
#include "Command.h"
#include <glm/glm.hpp>

namespace vkr
{
	class Camera;

	class MoveCommmand final : public Command 
	{
	public:
		MoveCommmand(Camera* cam, glm::vec3 m_Direction);
		~MoveCommmand() override = default;

		MoveCommmand(const MoveCommmand& other) = delete;
		MoveCommmand(MoveCommmand&& other) = delete;
		MoveCommmand& operator=(const MoveCommmand& other) = delete;
		MoveCommmand& operator=(MoveCommmand&& other) = delete;

		void Execute() override;

	private:

		Camera* m_pCamera;

		glm::vec3 m_Direction{};
	};
}