#pragma once
#include "Command.h"
#include <glm/glm.hpp>

namespace vkr
{
	class Camera;

	class RotateCommand final : public MouseCommand
	{
	public:
		RotateCommand(Camera* cam, float speed);
		~RotateCommand() override = default;

		RotateCommand(const RotateCommand& other) = delete;
		RotateCommand(RotateCommand&& other) = delete;
		RotateCommand& operator=(const RotateCommand& other) = delete;
		RotateCommand& operator=(RotateCommand&& other) = delete;

		void Execute(double deltaX, double deltaY) override;

	private:

		Camera* m_pCamera;

		float m_Speed{};
	};
}