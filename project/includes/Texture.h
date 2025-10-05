#pragma once
#ifndef VK_USE_PLATFORM_WIN32_KHR
	#define VK_USE_PLATFORM_WIN32_KHR
#endif
#ifndef GLFW_INCLUDE_VULKAN
	#define GLFW_INCLUDE_VULKAN
#endif
#include <GLFW/glfw3.h>

#include "vk_mem_alloc.h"

#include <string>


namespace vkr
{
	struct TextureCreateInfo
	{
		VmaAllocator Allocator;
		VkCommandPool CommandPool;
		VkQueue GraphicsQueue;
		VkDevice Device;
		VkPhysicalDevice PhysicalDevice;
	};

	class Texture final
	{
	public:

		Texture(const std::string& filePath, TextureCreateInfo& createInfo, VkFormat format);
		Texture(const unsigned char* pixelData, size_t dataSize, int texWidth, int texHeight, int channels, TextureCreateInfo& createInfo, VkFormat format);
		~Texture();

		// Delete copy constructor and copy assignment operator
		Texture(const Texture&) = delete;
		Texture& operator=(const Texture&) = delete;

		Texture(Texture&& other) noexcept;
		Texture& operator=(Texture&& other) noexcept;

		const VkImageView& GetImageView() { return m_TextureImageView; }
		const VkSampler& GetSampler() { return m_TextureSampler; }
		const VkImage& GetImage() { return m_TextureImage; }

	private:

		VmaAllocator m_Allocator{};
		VkDevice m_Device{};

		VkImage m_TextureImage{};
		VmaAllocation m_TextureImageAllocation{};

		VkImageView m_TextureImageView{};
		VkSampler m_TextureSampler{};

		void CreateTextureImage(const std::string& filePath, VkCommandPool& commandPool, VkQueue& graphicsQueue, VkFormat format);
		void CreateTextureImageFromMemory(const unsigned char* pixelData, size_t dataSize, int texWidth, int texHeight, int channels, VkCommandPool& commandPool, VkQueue& graphicsQueue);
		void CreateTextureImageView(VkFormat format);
		void CreateTextureSampler(const VkPhysicalDevice& physicalDevice);


	};

}