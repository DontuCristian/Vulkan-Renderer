#pragma once
#include "Command.h"
#include <glm/glm.hpp>

namespace vkr
{
	class Camera;

	class ZoomCommand final : public Command
	{
	public:
		ZoomCommand(Camera* cam, float zoomAmmount, bool zoomingIn);
		~ZoomCommand() override = default;

		ZoomCommand(const ZoomCommand& other) = delete;
		ZoomCommand(ZoomCommand&& other) = delete;
		ZoomCommand& operator=(const ZoomCommand& other) = delete;
		ZoomCommand& operator=(ZoomCommand&& other) = delete;

		void Execute() override;

	private:

		Camera* m_pCamera;

		float m_ZoomAmount{ 0.0f };
		bool m_IsZoomingIn{ true };
	};
}