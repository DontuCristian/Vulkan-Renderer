#include "ResourceManager.h"
#include"Material.h"
#include "RenderObject.h"
#include "Mesh.h"
#include "Texture.h"

#include "Renderer.h"

#include <tiny_obj_loader.h>

#ifndef TINYGLTF_IMPLEMENTATION
	#define TINYGLTF_IMPLEMENTATION
#endif

#ifndef STB_IMAGE_WRITE_IMPLEMENTATION
	#define STB_IMAGE_WRITE_IMPLEMENTATION
#endif


#include <tiny_gltf.h>

#include <glm/ext/matrix_transform.hpp>
#include <iostream>

namespace std {
	template<> struct hash<glm::vec2> {
		size_t operator()(const glm::vec2& v) const noexcept {
			size_t h1 = hash<float>()(v.x);
			size_t h2 = hash<float>()(v.y);
			return h1 ^ (h2 << 1);
		}
	};

	template<> struct hash<glm::vec3> {
		size_t operator()(const glm::vec3& v) const noexcept {
			size_t h1 = hash<float>()(v.x);
			size_t h2 = hash<float>()(v.y);
			size_t h3 = hash<float>()(v.z);
			return ((h1 ^ (h2 << 1)) >> 1) ^ (h3 << 1);
		}
	};

	template<> struct hash<glm::vec4> {
		size_t operator()(const glm::vec4& v) const noexcept {
			size_t h1 = hash<float>()(v.x);
			size_t h2 = hash<float>()(v.y);
			size_t h3 = hash<float>()(v.z);
			size_t h4 = hash<float>()(v.w);
			return (((h1 ^ (h2 << 1)) >> 1) ^ (h3 << 1)) ^ (h4 << 2);
		}
	};

	template<> struct hash<vkr::Geometry::Vertex> {
		size_t operator()(vkr::Geometry::Vertex const& v) const noexcept {
			size_t h1 = hash<glm::vec3>()(v.pos);
			size_t h2 = hash<glm::vec3>()(v.normal);
			size_t h3 = hash<glm::vec2>()(v.uv);
			size_t h4 = hash<glm::vec4>()(v.tangent);
			return (((h1 ^ (h2 << 1)) >> 1) ^ (h3 << 1)) ^ (h4 << 1);
		}
	};
}

void vkr::ResourceManager::Init(Renderer* renderer, Context::VulkanContext* context, Pipeline* pFullpassPipeline)
{
	m_pRenderer = renderer;
	m_pContext = context;
	m_GPassPipeline = pFullpassPipeline;
}


std::vector<vkr::RenderObject*> vkr::ResourceManager::LoadGLTFObjects(const std::string& baseDirectory, const std::string& fileName)
{
	tinygltf::TinyGLTF loader;
	tinygltf::Model model;
	std::string err, warn;

	std::string filePath = baseDirectory + "/" + fileName;
	bool ret = false;

	if (fileName.substr(fileName.find_last_of(".") + 1) == "glb") {
		ret = loader.LoadBinaryFromFile(&model, &err, &warn, filePath);
	}
	else {
		ret = loader.LoadASCIIFromFile(&model, &err, &warn, filePath);
	}

	if (!warn.empty()) {
		std::cout << "glTF warning: " << warn << std::endl;
	}
	if (!err.empty()) {
		throw std::runtime_error("glTF load error: " + err);
	}
	if (!ret) {
		throw std::runtime_error("Failed to load glTF file: " + filePath);
	}

	std::vector<RenderObject*> renderObjects;
	renderObjects.reserve(model.meshes.size());

	// If no materials exist, add a default
	if (model.materials.empty()) {
		tinygltf::Material defaultMat;
		defaultMat.emissiveFactor = { 1.0f, 0.0f, 1.0f };
		model.materials.push_back(defaultMat);
	}

	std::vector<vkr::Material*> materials{};
	std::vector<vkr::Geometry::Mesh*> meshes{};

	materials.reserve(model.materials.size());
	meshes.reserve(model.meshes.size());


	// --- 1. Load materials ---
	for (auto& gltfMat : model.materials) {
		PBRMetadata metadata{};
		Texture* emissive = nullptr;
		Texture* normal = nullptr;
		Texture* occlusion = nullptr;

		metadata.MetallicFactor = 1.0f;
		metadata.RoughnessFactor = 1.0f;

		// Base color factor
		if (gltfMat.values.count("baseColorFactor")) {
			auto factor = gltfMat.values.at("baseColorFactor").ColorFactor();
			metadata.BaseColorFactor = glm::vec4(factor[0], factor[1], factor[2], factor[3]);
		}

		// Base color texture
		if (gltfMat.values.count("baseColorTexture")) {
			int texIndex = gltfMat.values.at("baseColorTexture").TextureIndex();
			metadata.BaseColorTexture = LoadGLTFTexture(model, texIndex, baseDirectory, VK_FORMAT_R8G8B8A8_SRGB);
		}
		else {
			// Default texture if missing
			metadata.BaseColorTexture = CreateTexture("textures/viking_room.png", VK_FORMAT_R8G8B8A8_SRGB);
		}

		// Emissive texture
		if (gltfMat.emissiveTexture.index >= 0) {
			emissive = LoadGLTFTexture(model, gltfMat.emissiveTexture.index, baseDirectory, VK_FORMAT_R8G8B8A8_SRGB);
		}

		// Metallic-Roughness texture
		if (gltfMat.pbrMetallicRoughness.metallicRoughnessTexture.index >= 0) {
			metadata.MetallicRoughnessTexture = LoadGLTFTexture(model, gltfMat.pbrMetallicRoughness.metallicRoughnessTexture.index, baseDirectory, VK_FORMAT_R8G8B8A8_SRGB);
		}

		// Normal texture
		if (gltfMat.normalTexture.index >= 0) {
			normal = LoadGLTFTexture(model, gltfMat.normalTexture.index, baseDirectory, VK_FORMAT_R8G8B8A8_UNORM);
		}

		// Occlusion texture
		if (gltfMat.occlusionTexture.index >= 0) {
			occlusion = LoadGLTFTexture(model, gltfMat.occlusionTexture.index, baseDirectory, VK_FORMAT_R8G8B8A8_SRGB);
		}

		auto material = CreateMaterial(metadata,emissive,normal,occlusion);
		material->SetEmissiveFactor(glm::vec3(gltfMat.emissiveFactor[0], gltfMat.emissiveFactor[1], gltfMat.emissiveFactor[2]));
		material->SetAlphaBlending(gltfMat.alphaMode == "BLEND");
		material->SetDoubleSided(gltfMat.doubleSided);

		materials.push_back(material);
	}

	// --- 2. Load meshes ---
	for (auto& gltfMesh : model.meshes) {
		std::vector<Geometry::Vertex> vertices;
		std::unordered_map<int, std::vector<uint32_t>> materialToIndices;
		std::unordered_map<vkr::Geometry::Vertex, uint32_t> uniqueVertices;

		for (auto& primitive : gltfMesh.primitives) {
			if (primitive.mode != TINYGLTF_MODE_TRIANGLES) continue;

			// Load indices
			std::vector<uint32_t> primIndices = ReadGLTFIndices(model, primitive.indices);

			// Load vertices
			std::vector<Geometry::Vertex> primVertices = ReadGLTFVertices(model, primitive);

			// Deduplicate and map material IDs like OBJ loader
			for (size_t i = 0; i < primIndices.size(); i++) {
				Geometry::Vertex& v = primVertices[primIndices[i]];
				if (uniqueVertices.count(v) == 0) {
					uniqueVertices[v] = static_cast<uint32_t>(vertices.size());
					vertices.push_back(v);
				}
				uint32_t vIndex = uniqueVertices[v];
				int matID = primitive.material < 0 ? 0 : primitive.material;
				materialToIndices[matID].push_back(vIndex);
			}
		}

		// --- 3. Flatten into submeshes ---
		std::vector<uint32_t> allIndices;
		std::vector<vkr::Geometry::SubMesh> submeshes;

		for (auto& [matID, submeshIndices] : materialToIndices) {
			vkr::Geometry::SubMesh sub{};
			sub.IndexOffset = static_cast<uint32_t>(allIndices.size());
			sub.IndexCount = static_cast<uint32_t>(submeshIndices.size());
			sub.pMaterial = materials[matID];

			submeshes.push_back(sub);
			allIndices.insert(allIndices.end(), submeshIndices.begin(), submeshIndices.end());
		}

		// --- 4. Create Mesh & RenderObject ---
		meshes.push_back(CreateMesh(vertices, allIndices));
		meshes.back()->SetSubMeshes(std::move(submeshes));

		RenderObject* renderObject = new RenderObject();
		renderObject->m_ModelMatrix = glm::mat4(1.0f);
		renderObject->m_ModelMatrix = glm::scale(renderObject->m_ModelMatrix, glm::vec3(0.008f)); // Scale down by 10x
		renderObject->m_pMesh = meshes.back();

		renderObjects.push_back(renderObject);
	}

	return renderObjects;
}

std::vector<uint32_t> vkr::ResourceManager::ReadGLTFIndices(const tinygltf::Model& model, int accessorIndex)
{
	std::vector<uint32_t> indices;

	if (accessorIndex < 0) {
		return indices; // No indices
	}

	const tinygltf::Accessor& accessor = model.accessors[accessorIndex];
	const tinygltf::BufferView& bufferView = model.bufferViews[accessor.bufferView];
	const tinygltf::Buffer& buffer = model.buffers[bufferView.buffer];

	const unsigned char* dataPtr = buffer.data.data() + bufferView.byteOffset + accessor.byteOffset;

	indices.reserve(accessor.count);

	switch (accessor.componentType)
	{
	case TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE:
	{
		const uint8_t* buf = reinterpret_cast<const uint8_t*>(dataPtr);
		for (size_t i = 0; i < accessor.count; i++) {
			indices.push_back(static_cast<uint32_t>(buf[i]));
		}
		break;
	}
	case TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT:
	{
		const uint16_t* buf = reinterpret_cast<const uint16_t*>(dataPtr);
		for (size_t i = 0; i < accessor.count; i++) {
			indices.push_back(static_cast<uint32_t>(buf[i]));
		}
		break;
	}
	case TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT:
	{
		const uint32_t* buf = reinterpret_cast<const uint32_t*>(dataPtr);
		for (size_t i = 0; i < accessor.count; i++) {
			indices.push_back(buf[i]);
		}
		break;
	}
	default:
		throw std::runtime_error("Unsupported index component type in glTF");
	}

	return indices;
}

vkr::Texture* vkr::ResourceManager::LoadGLTFTexture(const tinygltf::Model& model, int texIndex, const std::string& baseDirectory, VkFormat format)
{
	if (texIndex < 0 || texIndex >= (int)model.textures.size()) {
		// Fallback texture
		return CreateTexture("textures/viking_room.png", format);
	}

	const tinygltf::Texture& texture = model.textures[texIndex];
	if (texture.source < 0 || texture.source >= (int)model.images.size()) {
		return CreateTexture("textures/viking_room.png", format);
	}

	const tinygltf::Image& image = model.images[texture.source];
	Texture* pTexture;


	if (!image.uri.empty()) {
		// External file or base64-encoded data
		if (image.uri.find("data:") == 0) {
			// Embedded base64 (TinyGLTF should decode into image.image already)
			pTexture = CreateTextureFromMemory(image.image.data(),
				image.image.size(),
				image.width,
				image.height,
				image.component, format);
		}
		else {
			// External file
			std::string texPath = baseDirectory + "/" + image.uri;
			pTexture = CreateTexture(texPath, format);
		}
	}
	else if (!image.image.empty()) {
		// Binary GLB embedded image
		pTexture = CreateTextureFromMemory(image.image.data(),
			image.image.size(),
			image.width,
			image.height,
			image.component, format);
	}
	else {
		pTexture = CreateTexture("textures/viking_room.png", format);
	}

	return pTexture;
}

std::vector<vkr::Geometry::Vertex> vkr::ResourceManager::ReadGLTFVertices(const tinygltf::Model& model, const tinygltf::Primitive& primitive)
{
	std::vector<vkr::Geometry::Vertex> vertices;

	// --- POSITION ---
	auto posIt = primitive.attributes.find("POSITION");
	if (posIt == primitive.attributes.end()) {
		throw std::runtime_error("glTF primitive missing POSITION attribute");
	}
	const tinygltf::Accessor& posAccessor = model.accessors[posIt->second];
	const tinygltf::BufferView& posBufferView = model.bufferViews[posAccessor.bufferView];
	const tinygltf::Buffer& posBuffer = model.buffers[posBufferView.buffer];
	const float* posData = reinterpret_cast<const float*>(
		posBuffer.data.data() + posBufferView.byteOffset + posAccessor.byteOffset
		);

	vertices.resize(posAccessor.count);
	for (size_t i = 0; i < posAccessor.count; i++) {
		vertices[i].pos = glm::vec3(posData[i * 3 + 0], posData[i * 3 + 1], posData[i * 3 + 2]);
	}

	// --- NORMAL ---
	auto normIt = primitive.attributes.find("NORMAL");
	if (normIt != primitive.attributes.end()) {
		const tinygltf::Accessor& normAccessor = model.accessors[normIt->second];
		const tinygltf::BufferView& normBufferView = model.bufferViews[normAccessor.bufferView];
		const tinygltf::Buffer& normBuffer = model.buffers[normBufferView.buffer];
		const float* normData = reinterpret_cast<const float*>(
			normBuffer.data.data() + normBufferView.byteOffset + normAccessor.byteOffset
			);
		for (size_t i = 0; i < normAccessor.count; i++) {
			vertices[i].normal = glm::vec3(normData[i * 3 + 0], normData[i * 3 + 1], normData[i * 3 + 2]);
		}
	}

	// --- TEXCOORD_0 ---
	auto uvIt = primitive.attributes.find("TEXCOORD_0");
	if (uvIt != primitive.attributes.end()) {
		const tinygltf::Accessor& uvAccessor = model.accessors[uvIt->second];
		const tinygltf::BufferView& uvBufferView = model.bufferViews[uvAccessor.bufferView];
		const tinygltf::Buffer& uvBuffer = model.buffers[uvBufferView.buffer];
		const float* uvData = reinterpret_cast<const float*>(
			uvBuffer.data.data() + uvBufferView.byteOffset + uvAccessor.byteOffset
			);

		for (size_t i = 0; i < uvAccessor.count; i++) {
			// glTF: do NOT flip V
			vertices[i].uv = glm::vec2(uvData[i * 2 + 0], uvData[i * 2 + 1]);
		}
	}

	// --- TANGENT ---
	auto tanIt = primitive.attributes.find("TANGENT");
	if (tanIt != primitive.attributes.end()) {
		const tinygltf::Accessor& tanAccessor = model.accessors[tanIt->second];
		const tinygltf::BufferView& tanBufferView = model.bufferViews[tanAccessor.bufferView];
		const tinygltf::Buffer& tanBuffer = model.buffers[tanBufferView.buffer];
		const float* tanData = reinterpret_cast<const float*>(
			tanBuffer.data.data() + tanBufferView.byteOffset + tanAccessor.byteOffset
			);
		for (size_t i = 0; i < tanAccessor.count; i++) {
			vertices[i].tangent = glm::vec4(tanData[i * 4 + 0], tanData[i * 4 + 1], tanData[i * 4 + 2], tanData[i * 4 + 3]);
		}
	}

	for (auto& v : vertices) {
		v.color = glm::vec3(1.0f, 1.0f, 1.0f);
	}

	return vertices;
}

vkr::Material* vkr::ResourceManager::CreateMaterial(PBRMetadata& metadata, Texture* emissive, Texture* normal, Texture* occlusion)
{
	VulkanData vkData{
		m_pContext,
		m_pRenderer,
		m_GPassPipeline
	};

	return new Material(vkData,metadata,emissive,normal,occlusion);
}

vkr::Geometry::Mesh* vkr::ResourceManager::CreateMesh(const std::vector<Geometry::Vertex>& vertices, const std::vector<uint32_t>& indices)
{
	// Create a mesh with the loaded data
	vkr::Geometry::MeshCreateInfo meshCreateInfo{
		m_pContext->GetAllocator(),
		m_pRenderer->GetCommandPool(),
		m_pContext->GetGraphicsQueue(),
		m_pContext->GetDevice()
	};

	return new vkr::Geometry::Mesh(vertices, indices, meshCreateInfo);
}

vkr::Texture* vkr::ResourceManager::CreateTexture(const std::string& filePath, VkFormat format)
{
	vkr::TextureCreateInfo textCreateInfo{
			m_pContext->GetAllocator(),
			m_pRenderer->GetCommandPool(),
			m_pContext->GetGraphicsQueue(),
			m_pContext->GetDevice(),
			m_pContext->GetPhysicalDevice()
	};

	return new vkr::Texture(filePath, textCreateInfo, format);
}

vkr::Texture* vkr::ResourceManager::CreateTextureFromMemory(const unsigned char* pixelData, size_t dataSize, int texWidth, int texHeight, int channels, VkFormat format)
{
	vkr::TextureCreateInfo textCreateInfo{
		m_pContext->GetAllocator(),
		m_pRenderer->GetCommandPool(),
		m_pContext->GetGraphicsQueue(),
		m_pContext->GetDevice(),
		m_pContext->GetPhysicalDevice()
	};

	return new vkr::Texture(pixelData, dataSize, texWidth, texHeight, channels, textCreateInfo, format);
}

// Fix backslashes
std::string vkr::ResourceManager::NormalizeFilePath(const std::string& filepath) 
{
	std::string result;
	result.reserve(filepath.size());

	size_t i = 0;
	while (i < filepath.size()) {
		if (filepath[i] == '\\') {
			// Skip over any number of consecutive backslashes
			while (i < filepath.size() && filepath[i] == '\\') {
				++i;
			}
			result += '\\'; // Replace with single forward slash
		}
		else {
			result += filepath[i];
			++i;
		}
	}

	return result;
}


