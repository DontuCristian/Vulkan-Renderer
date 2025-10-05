#pragma once
#include "Singleton.h"
#include "RenderObject.h"
#include <string>
#include <vector>


namespace tinygltf
{
	class Model;
	struct Primitive;
}

namespace vkr
{
	namespace Context
	{
		class VulkanContext;
	}
	class Renderer;

	namespace Geometry
	{
		struct Vertex;
		class Mesh;
		struct MeshCreateInfo;
	}
	class Texture;
	struct TextureCreateInfo;
	class Material;

	class ResourceManager : public Singleton<ResourceManager>
	{
	public:
		ResourceManager() = default;
		~ResourceManager() = default;
		std::vector<RenderObject*> LoadGLTFObjects(const std::string& baseDirectory, const std::string& fileName);

		void Init(Renderer* pRenderer, Context::VulkanContext* pContext, Pipeline* pFullpassPipeline);
		void Cleanup();
	private:

		Geometry::Mesh* CreateMesh(const std::vector<Geometry::Vertex>& vertices, const std::vector<uint32_t>& indices);
		Texture* CreateTexture(const std::string& filePath, VkFormat format);
		Material* CreateMaterial(PBRMetadata& metadata, Texture* emissive, Texture* normal, Texture* occlusion);

		std::vector<vkr::Geometry::Vertex> ReadGLTFVertices(const tinygltf::Model& model, const tinygltf::Primitive& primitive);
		std::vector<uint32_t> ReadGLTFIndices(const tinygltf::Model& model, int accessorIndex);
		Texture* LoadGLTFTexture(const tinygltf::Model& model, int texIndex, const std::string& baseDirectory, VkFormat format);
		Texture* CreateTextureFromMemory(const unsigned char* pixelData, size_t dataSize, int texWidth, int texHeight, int channels, VkFormat format);

		std::string NormalizeFilePath(const std::string& filepath);

		Renderer* m_pRenderer{};
		Context::VulkanContext* m_pContext{};
		Pipeline* m_GPassPipeline{};
	};

}