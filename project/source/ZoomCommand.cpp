#include "ZoomCommand.h"
#include "Camera.h"
#include <stdexcept>

vkr::ZoomCommand::ZoomCommand(Camera* cam, float zoomAmmount, bool zoomingIn) :
	m_pCamera{ cam },
	m_ZoomAmount{zoomAmmount},
	m_IsZoomingIn{ zoomingIn }
{

}

void vkr::ZoomCommand::Execute()
{
	if (m_pCamera)
	{
		m_pCamera->Zoom(m_ZoomAmount, m_IsZoomingIn);
	}
	else
	{
		throw std::runtime_error("Camera is not initialized in ZoomCommand");
	}
}