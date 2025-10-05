#include "RenderObject.h"
#include <glm/ext/matrix_transform.hpp>


vkr::RenderObject::RenderObject(RenderObject&& other) noexcept :
	m_ModelMatrix(std::move(other.m_ModelMatrix)),
	m_pMesh(std::move(other.m_pMesh))
{
}

vkr::RenderObject& vkr::RenderObject::operator=(RenderObject&& other) noexcept
{
	if (this != &other)
	{
		m_ModelMatrix = std::move(other.m_ModelMatrix);
		m_pMesh = std::move(other.m_pMesh);
	}
	return *this;
}

vkr::RenderObject::RenderObject(const RenderObject& other) noexcept :
	m_ModelMatrix(other.m_ModelMatrix),
	m_pMesh(other.m_pMesh)
{
}

vkr::RenderObject& vkr::RenderObject::operator=(const RenderObject& other) noexcept
{
	if (this != &other)
	{
		m_ModelMatrix = other.m_ModelMatrix;
		m_pMesh = other.m_pMesh;
	}
	return *this;
}

void vkr::RenderObject::Update(float dt) 
{
	//Rotate(5.f * dt, glm::vec3(0.0f, 0.0f, 1.0f));
}

void vkr::RenderObject::Render(VkCommandBuffer commandBuffer, uint32_t currentFrame, PipelineType type) const
{
	if (m_pMesh)
	{
		m_pMesh->Draw(commandBuffer, currentFrame, m_ModelMatrix, type);
	}
}

void vkr::RenderObject::Rotate(float angle, const glm::vec3& axis)
{
	m_ModelMatrix = glm::rotate(m_ModelMatrix, angle, axis);
}

void vkr::RenderObject::Translate(const glm::vec3& translation) 
{
	m_ModelMatrix = glm::translate(m_ModelMatrix, translation);
}


void vkr::RenderObject::Scale(const glm::vec3& scale)
{
	m_ModelMatrix = glm::scale(m_ModelMatrix, scale);
}
