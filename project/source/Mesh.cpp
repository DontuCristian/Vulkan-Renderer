#pragma once
#include "Mesh.h"
#include "Helpers.h"
#ifndef TINYOBJLOADER_IMPLEMENTATION
	#define TINYOBJLOADER_IMPLEMENTATION
#endif
#include <tiny_obj_loader.h>

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/hash.hpp>

#define VMA_IMPLEMENTATION
#include "vk_mem_alloc.h"

#include "Material.h"
#include "GlobalLoadedFuncs.h"

vkr::Geometry::Mesh::Mesh(const std::vector<Vertex>& vertices, const std::vector<uint32_t>& indices, MeshCreateInfo& createInfo)
	: m_Vertices(vertices), m_Indices(indices)
{
	m_Allocator = createInfo.Allocator;
	CreateVertexBuffer(createInfo.CommandPool, createInfo.Device, createInfo.GraphicsQueue);
	CreateIndicesBuffer(createInfo.CommandPool, createInfo.Device, createInfo.GraphicsQueue);
}

vkr::Geometry::Mesh::Mesh(Mesh&& other) noexcept :
	m_SubMeshes(std::move(other.m_SubMeshes)),
	m_Vertices(std::move(other.m_Vertices)),
	m_Indices(std::move(other.m_Indices)),
	m_VertexBuffer(other.m_VertexBuffer),
	m_IndexBuffer(other.m_IndexBuffer),
	m_VertexBufferAllocation(other.m_VertexBufferAllocation),
	m_IndicesBufferAllocation(other.m_IndicesBufferAllocation),
	m_Allocator(other.m_Allocator)
{
	other.m_VertexBuffer = VK_NULL_HANDLE;
	other.m_IndexBuffer = VK_NULL_HANDLE;
	other.m_VertexBufferAllocation = nullptr;
	other.m_IndicesBufferAllocation = nullptr;
}

vkr::Geometry::Mesh& vkr::Geometry::Mesh::operator=(Mesh&& other) noexcept
{
	if (this != &other)
	{
		m_SubMeshes = std::move(other.m_SubMeshes);
		m_Vertices = std::move(other.m_Vertices);
		m_Indices = std::move(other.m_Indices);
		m_VertexBuffer = other.m_VertexBuffer;
		m_IndexBuffer = other.m_IndexBuffer;
		m_VertexBufferAllocation = other.m_VertexBufferAllocation;
		m_IndicesBufferAllocation = other.m_IndicesBufferAllocation;
		m_Allocator = other.m_Allocator;


		other.m_VertexBuffer = VK_NULL_HANDLE;
		other.m_IndexBuffer = VK_NULL_HANDLE;
		other.m_VertexBufferAllocation = nullptr;
		other.m_IndicesBufferAllocation = nullptr;
	}
	return *this;
}

vkr::Geometry::Mesh::~Mesh()
{
	if(m_VertexBuffer)
		vmaDestroyBuffer(m_Allocator, m_VertexBuffer, m_VertexBufferAllocation);
	if (m_IndexBuffer)
		vmaDestroyBuffer(m_Allocator, m_IndexBuffer, m_IndicesBufferAllocation);
}

void vkr::Geometry::Mesh::CreateVertexBuffer(VkCommandPool& commandPool, VkDevice& device, VkQueue& graphicsQueue)
{
	VkDeviceSize bufferSize = sizeof(m_Vertices[0]) * m_Vertices.size();

	// Create the staging buffer
	VkBuffer stagingBuffer;
	VmaAllocation stagingBufferAllocation;
	CreateBuffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_MEMORY_USAGE_CPU_ONLY, stagingBuffer, stagingBufferAllocation, m_Allocator);

	// Map the buffer memory and copy the vertex data to it
	void* data;
	vmaMapMemory(m_Allocator, stagingBufferAllocation, &data);
	memcpy(data, m_Vertices.data(), static_cast<size_t>(bufferSize));
	vmaUnmapMemory(m_Allocator, stagingBufferAllocation);

	// Create the device-local buffer
	CreateBuffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, VMA_MEMORY_USAGE_GPU_ONLY, m_VertexBuffer, m_VertexBufferAllocation, m_Allocator);

	// Copy data from the staging buffer to the device-local buffer
	CopyBuffer(stagingBuffer, m_VertexBuffer, bufferSize, commandPool, device, graphicsQueue);

	// Clean up the staging buffer
	vmaDestroyBuffer(m_Allocator, stagingBuffer, stagingBufferAllocation);
}

void vkr::Geometry::Mesh::CreateIndicesBuffer(VkCommandPool& commandPool, VkDevice& device, VkQueue& graphicsQueue)
{

	VkDeviceSize bufferSize = sizeof(m_Indices[0]) * m_Indices.size();

	VkBuffer stagingBuffer;
	VmaAllocation stagingBufferAllocation;
	CreateBuffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_MEMORY_USAGE_CPU_ONLY, stagingBuffer, stagingBufferAllocation, m_Allocator);

	void* data;
	vmaMapMemory(m_Allocator, stagingBufferAllocation, &data);
	memcpy(data, m_Indices.data(), static_cast<size_t>(bufferSize));
	vmaUnmapMemory(m_Allocator, stagingBufferAllocation);

	CreateBuffer(bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT, VMA_MEMORY_USAGE_GPU_ONLY, m_IndexBuffer, m_IndicesBufferAllocation, m_Allocator);

	// Copy data from the staging buffer to the device-local buffer
	CopyBuffer(stagingBuffer, m_IndexBuffer, bufferSize, commandPool, device, graphicsQueue);

	// Clean up the staging buffer
	vmaDestroyBuffer(m_Allocator, stagingBuffer, stagingBufferAllocation);
}

void vkr::Geometry::Mesh::SetSubMeshes(std::vector<SubMesh>&& submeshes )
{
	m_SubMeshes = std::move(submeshes);
}

void vkr::Geometry::Mesh::Draw(VkCommandBuffer& commandBuffer, uint32_t currentFrame, const glm::mat4& modelMatrix, vkr::PipelineType type)
{
	VkBuffer vertexBuffers[] = { m_VertexBuffer };
	VkDeviceSize offsets[] = { 0 };
	vkCmdBindVertexBuffers(commandBuffer, 0, 1, vertexBuffers, offsets);
	vkCmdBindIndexBuffer(commandBuffer, m_IndexBuffer, 0, VK_INDEX_TYPE_UINT32);

	auto bindings = Vertex::GetBindingDescription();
	auto attributes = Vertex::GetAttributeDescriptions();

	vkCmdSetVertexInput
	(commandBuffer,
		1,
		&bindings,
		static_cast<uint32_t>(attributes.size()),
		attributes.data()
	);

	for (auto& subMesh : m_SubMeshes)
	{

		vkCmdPushConstants(
			commandBuffer,
			subMesh.pMaterial->GetPipeline()->GetPipelineLayout(),
			VK_SHADER_STAGE_VERTEX_BIT,
			0,
			sizeof(glm::mat4),
			&modelMatrix
		);

		switch (type)
		{
		case vkr::PipelineType::DepthPrepass:
			subMesh.pMaterial->Bind(commandBuffer, currentFrame);
			break;
		case vkr::PipelineType::GPass:
		{
			subMesh.pMaterial->PushConstantsCommand(commandBuffer);
			subMesh.pMaterial->Bind(commandBuffer, currentFrame);
			break;
		}
		}

		vkCmdDrawIndexed(commandBuffer, subMesh.IndexCount, 1, subMesh.IndexOffset, 0, 0);

	}
}