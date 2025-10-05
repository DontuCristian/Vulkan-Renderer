#include "MoveCommand.h"
#include "Camera.h"
#include <stdexcept>

vkr::MoveCommmand::MoveCommmand(Camera* cam, glm::vec3 dir):
	m_pCamera{cam},
	m_Direction{ dir }
{
}

void vkr::MoveCommmand::Execute()
{

	if (m_pCamera)
	{
		m_pCamera->MoveCamera(m_Direction);
	}
	else
	{
		throw std::runtime_error("Camera is not initialized in MoveCommand");
	}

}
