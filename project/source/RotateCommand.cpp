#include "RotateCommand.h"
#include "Camera.h"
#include <stdexcept>

vkr::RotateCommand::RotateCommand(Camera* cam, float speed):
	m_pCamera{ cam },
	m_Speed{ speed }
{

}

void vkr::RotateCommand::Execute(double deltaX, double deltaY)
{
	if (m_pCamera)
	{

		m_pCamera->RotateCamera(deltaX * m_Speed, -deltaY * m_Speed);

	}
	else
	{
		throw std::runtime_error("Camera is not initialized in RotateCommand");
	}
}