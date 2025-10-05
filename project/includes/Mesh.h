#pragma once
#define VK_USE_PLATFORM_WIN32_KHR
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include "vk_mem_alloc.h"

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEFAULT_ALIGNED_GENTYPES
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>

#include <string>
#include <array>
#include <vector>

namespace vkr
{
	enum class PipelineType;
	class Material;

	namespace Geometry
	{
		struct Vertex
		{
			glm::vec3 pos;
			glm::vec3 color;
			glm::vec2 uv;
			glm::vec3 normal;
			glm::vec4 tangent;


			static VkVertexInputBindingDescription2EXT GetBindingDescription() {
				VkVertexInputBindingDescription2EXT bindingDescription{};
				bindingDescription.sType = VK_STRUCTURE_TYPE_VERTEX_INPUT_BINDING_DESCRIPTION_2_EXT;
				bindingDescription.binding = 0;
				bindingDescription.stride = sizeof(Vertex);
				bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
				bindingDescription.divisor = 1;

				return bindingDescription;
			}

			static std::array<VkVertexInputAttributeDescription2EXT, 5> GetAttributeDescriptions()
			{
				std::array<VkVertexInputAttributeDescription2EXT, 5> attributeDescriptions{};

				attributeDescriptions[0].sType = VK_STRUCTURE_TYPE_VERTEX_INPUT_ATTRIBUTE_DESCRIPTION_2_EXT;
				attributeDescriptions[0].binding = 0;
				attributeDescriptions[0].location = 0;
				attributeDescriptions[0].format = VK_FORMAT_R32G32B32_SFLOAT;
				attributeDescriptions[0].offset = offsetof(Vertex, pos);

				attributeDescriptions[1].sType = VK_STRUCTURE_TYPE_VERTEX_INPUT_ATTRIBUTE_DESCRIPTION_2_EXT;
				attributeDescriptions[1].binding = 0;
				attributeDescriptions[1].location = 1;
				attributeDescriptions[1].format = VK_FORMAT_R32G32B32_SFLOAT;
				attributeDescriptions[1].offset = offsetof(Vertex, color);

				attributeDescriptions[2].sType = VK_STRUCTURE_TYPE_VERTEX_INPUT_ATTRIBUTE_DESCRIPTION_2_EXT;
				attributeDescriptions[2].binding = 0;
				attributeDescriptions[2].location = 2;
				attributeDescriptions[2].format = VK_FORMAT_R32G32_SFLOAT;
				attributeDescriptions[2].offset = offsetof(Vertex, uv);

				attributeDescriptions[3].sType = VK_STRUCTURE_TYPE_VERTEX_INPUT_ATTRIBUTE_DESCRIPTION_2_EXT;
				attributeDescriptions[3].binding = 0;
				attributeDescriptions[3].location = 3;
				attributeDescriptions[3].format = VK_FORMAT_R32G32B32_SFLOAT;
				attributeDescriptions[3].offset = offsetof(Vertex, normal);

				attributeDescriptions[4].sType = VK_STRUCTURE_TYPE_VERTEX_INPUT_ATTRIBUTE_DESCRIPTION_2_EXT;
				attributeDescriptions[4].binding = 0;
				attributeDescriptions[4].location = 4;
				attributeDescriptions[4].format = VK_FORMAT_R32G32B32A32_SFLOAT;
				attributeDescriptions[4].offset = offsetof(Vertex, tangent);

				return attributeDescriptions;
			}

			bool operator==(const Vertex& other) const {
				return pos == other.pos && color == other.color && uv == other.uv && normal == other.normal && tangent == other.tangent;
			}
		};

		struct SubMesh
		{
			SubMesh(uint32_t count, uint32_t offset, Material* pMat)
				: IndexCount(count), IndexOffset(offset), pMaterial(pMat) 
			{}

			SubMesh() = default;
			~SubMesh() = default;

			uint32_t IndexOffset = 0;
			uint32_t IndexCount = 0;
			vkr::Material* pMaterial = nullptr;
		};

		struct MeshCreateInfo
		{
			VmaAllocator Allocator;
			VkCommandPool CommandPool;
			VkQueue GraphicsQueue;
			VkDevice Device;
		};

		class Mesh final
		{
		public:
			~Mesh();
			Mesh(const std::vector<Vertex>& vertices, const std::vector<uint32_t>& indices, MeshCreateInfo& createInfo);

			// Delete copy constructor and copy assignment operator
			Mesh(const Mesh&) = delete;
			Mesh& operator=(const Mesh&) = delete;

			Mesh(Mesh&& other) noexcept;
			Mesh& operator=(Mesh&& other) noexcept;

			void Draw(VkCommandBuffer& commandBuffer, uint32_t currentFrame, const glm::mat4& modelMatrix, vkr::PipelineType type);

			const VkBuffer& GetVertexBuffer() { return m_VertexBuffer; }
			const VkBuffer& GetIndexBuffer() { return m_IndexBuffer; }

			const std::vector<Vertex>& GetVertices() { return m_Vertices; }
			const std::vector<uint32_t>& GetIndices() { return m_Indices; }

			void SetSubMeshes(std::vector<SubMesh>&& submeshes);

		private:
			void CreateVertexBuffer(VkCommandPool& commandPool, VkDevice& device, VkQueue& graphicsQueue);
			void CreateIndicesBuffer(VkCommandPool& commandPool, VkDevice& device, VkQueue& graphicsQueue);

			std::vector<Vertex>   m_Vertices{};
			std::vector<uint32_t> m_Indices{};

			std::vector<SubMesh> m_SubMeshes{};

			VkBuffer m_VertexBuffer{};
			VkBuffer m_IndexBuffer{};

			VmaAllocation m_VertexBufferAllocation{};
			VmaAllocation m_IndicesBufferAllocation{};

			VmaAllocator m_Allocator{};
		};

	}
}