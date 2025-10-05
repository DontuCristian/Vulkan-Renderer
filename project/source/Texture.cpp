#pragma once
#include "Texture.h"
#include "Helpers.h"

#ifndef STB_IMAGE_IMPLEMENTATION
	#define STB_IMAGE_IMPLEMENTATION
#endif // !STB_IMAGE_IMPLEMENTATION

#include <stb_image.h>
#include <stdexcept>
#include <cstring>
#include <iostream>
#include <filesystem>


#include "vk_mem_alloc.h"

vkr::Texture::Texture(const std::string& filePath, TextureCreateInfo& createInfo, VkFormat format)
{
	m_Allocator = createInfo.Allocator;
	m_Device = createInfo.Device;

	CreateTextureImage(filePath, createInfo.CommandPool, createInfo.GraphicsQueue, format);
	CreateTextureImageView(format);
	CreateTextureSampler(createInfo.PhysicalDevice);
}

vkr::Texture::Texture(const unsigned char* pixelData, size_t dataSize, int texWidth, int texHeight, int channels, TextureCreateInfo& createInfo, VkFormat format)
{
	m_Device = createInfo.Device;
	m_Allocator = createInfo.Allocator;

	CreateTextureImageFromMemory(pixelData, dataSize, texWidth, texHeight, channels, createInfo.CommandPool, createInfo.GraphicsQueue);
	CreateTextureImageView(format);
	CreateTextureSampler(createInfo.PhysicalDevice);
}

vkr::Texture::Texture(Texture&& other) noexcept :
	m_Allocator(other.m_Allocator),
	m_Device(other.m_Device),
	m_TextureImage(other.m_TextureImage),
	m_TextureImageAllocation(other.m_TextureImageAllocation),
	m_TextureImageView(other.m_TextureImageView),
	m_TextureSampler(other.m_TextureSampler)
{
	other.m_TextureImage = VK_NULL_HANDLE;
	other.m_TextureImageAllocation = nullptr;
	other.m_TextureImageView = VK_NULL_HANDLE;
	other.m_TextureSampler = VK_NULL_HANDLE;
}

vkr::Texture& vkr::Texture::operator=(Texture&& other) noexcept
{
	if (this != &other)
	{
		m_Allocator = other.m_Allocator;
		m_Device = other.m_Device;
		m_TextureImage = other.m_TextureImage;
		m_TextureImageAllocation = other.m_TextureImageAllocation;
		m_TextureImageView = other.m_TextureImageView;
		m_TextureSampler = other.m_TextureSampler;


		other.m_TextureImage = VK_NULL_HANDLE;
		other.m_TextureImageAllocation = nullptr;
		other.m_TextureImageView = VK_NULL_HANDLE;
		other.m_TextureSampler = VK_NULL_HANDLE;
	}
	return *this;
}

vkr::Texture::~Texture()
{
	vkDestroySampler(m_Device, m_TextureSampler, nullptr);
	vkDestroyImageView(m_Device, m_TextureImageView, nullptr);
	vmaDestroyImage(m_Allocator, m_TextureImage, m_TextureImageAllocation);
}


void vkr::Texture::CreateTextureImage(const std::string& filePath, VkCommandPool& commandPool, VkQueue& graphicsQueue, VkFormat format)
{
	int texWidth, texHeight, texChannels;

	stbi_uc* pixels = stbi_load(filePath.c_str(), &texWidth, &texHeight, &texChannels, STBI_rgb_alpha);
	VkDeviceSize imageSize = static_cast<VkDeviceSize>(texWidth) * static_cast<VkDeviceSize>(texHeight) * 4;

	if (!pixels)
	{
		throw std::runtime_error("Failed to load texture image!");
	}
	VkBuffer stagingBuffer{};
	VmaAllocation stagingBufferAllocation{};

	CreateBuffer(imageSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_MEMORY_USAGE_CPU_ONLY, stagingBuffer, stagingBufferAllocation, m_Allocator);

	void* data{};

	vmaMapMemory(m_Allocator, stagingBufferAllocation, &data);
	memcpy(data, pixels, static_cast<size_t>(imageSize));
	vmaUnmapMemory(m_Allocator, stagingBufferAllocation);

	stbi_image_free(pixels);

	CreateImage(texWidth, texHeight, format, VK_IMAGE_TILING_OPTIMAL, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, 
		VMA_MEMORY_USAGE_GPU_ONLY, m_TextureImage, m_TextureImageAllocation,m_Allocator);

	TransitionImageLayout(m_TextureImage, format, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, commandPool, m_Device, graphicsQueue);
	CopyBufferToImage(stagingBuffer, m_TextureImage, static_cast<uint32_t>(texWidth), static_cast<uint32_t>(texHeight), commandPool, m_Device,graphicsQueue);
	TransitionImageLayout(m_TextureImage, format, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, commandPool, m_Device, graphicsQueue);

	vmaDestroyBuffer(m_Allocator, stagingBuffer, stagingBufferAllocation);

}

void vkr::Texture::CreateTextureImageFromMemory(const unsigned char* pixelData, size_t dataSize, int texWidth, int texHeight, int channels, VkCommandPool& commandPool, VkQueue& graphicsQueue)
{
	VkDeviceSize imageSize = texWidth * texHeight * channels;

	// 1. Create staging buffer
	VkBuffer stagingBuffer;
	VmaAllocation stagingBufferAllocation;
	CreateBuffer(imageSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_MEMORY_USAGE_CPU_ONLY, stagingBuffer, stagingBufferAllocation,m_Allocator);

	// Copy pixel data into staging buffer
	void* data;
	vmaMapMemory(m_Allocator, stagingBufferAllocation, &data);
	memcpy(data, pixelData, static_cast<size_t>(imageSize));
	vmaUnmapMemory(m_Allocator, stagingBufferAllocation);

	CreateImage(texWidth, texHeight, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_TILING_OPTIMAL, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
		VMA_MEMORY_USAGE_GPU_ONLY, m_TextureImage, m_TextureImageAllocation, m_Allocator);

	TransitionImageLayout(m_TextureImage, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, commandPool, m_Device, graphicsQueue);
	CopyBufferToImage(stagingBuffer, m_TextureImage, static_cast<uint32_t>(texWidth), static_cast<uint32_t>(texHeight), commandPool, m_Device, graphicsQueue);
	TransitionImageLayout(m_TextureImage, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, commandPool, m_Device, graphicsQueue);

	vmaDestroyBuffer(m_Allocator, stagingBuffer, stagingBufferAllocation);
}

void vkr::Texture::CreateTextureImageView(VkFormat format)
{
	m_TextureImageView = CreateImageView(m_TextureImage, format, VK_IMAGE_ASPECT_COLOR_BIT, m_Device);
}

void vkr::Texture::CreateTextureSampler(const VkPhysicalDevice& physicalDevice)
{

	VkSamplerCreateInfo samplerInfo{};

	samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
	samplerInfo.magFilter = VK_FILTER_LINEAR;
	samplerInfo.minFilter = VK_FILTER_LINEAR;
	samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
	samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
	samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
	samplerInfo.anisotropyEnable = VK_TRUE;

	VkPhysicalDeviceProperties properties{};
	vkGetPhysicalDeviceProperties(physicalDevice, &properties);

	samplerInfo.maxAnisotropy = properties.limits.maxSamplerAnisotropy;
	samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
	samplerInfo.unnormalizedCoordinates = VK_FALSE;
	samplerInfo.compareEnable = VK_FALSE;
	samplerInfo.compareOp = VK_COMPARE_OP_ALWAYS;
	samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
	samplerInfo.mipLodBias = 0.0f;
	samplerInfo.minLod = 0.0f;
	samplerInfo.maxLod = 0.0f;

	VkResult result = vkCreateSampler(m_Device, &samplerInfo, nullptr, &m_TextureSampler);

	if (result != VK_SUCCESS)
	{
		throw std::runtime_error("Failed to create texture sampler!");
	}


}
