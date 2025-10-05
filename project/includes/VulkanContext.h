#pragma once
#include "GlobalLoadedFuncs.h"

#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>

#include "vk_mem_alloc.h"

#include <optional>

#include "Helpers.h"

namespace vkr
{
	namespace Context
	{
		//Struct to hold the queue family indices
		struct QueueFamilyIndices {
			std::optional<uint32_t> graphicsFamily;
			std::optional<uint32_t> presentFamily;

			bool IsComplete() const {
				return graphicsFamily.has_value() && presentFamily.has_value();
			}
		};

		//Struct to hold the swapchain support details
		struct SwapchainSupportDetails {
			VkSurfaceCapabilitiesKHR capabilities;
			std::vector<VkSurfaceFormatKHR> formats;
			std::vector<VkPresentModeKHR> presentModes;
		};

		class VulkanContext final
		{
		public:

			VulkanContext() = default;
			~VulkanContext() = default;

			void Init(GLFWwindow* window);
			void Cleanup();

			SwapchainSupportDetails QuerySwapchainSupport(VkPhysicalDevice device) const;
			QueueFamilyIndices FindQueueFamilies(VkPhysicalDevice device) const;

			VkInstance GetInstance() const { return m_Instance; }
 			VkDevice GetDevice() const { return m_Device; }
			VkPhysicalDevice GetPhysicalDevice() const { return m_PhysicalDevice; }
			VkQueue GetGraphicsQueue() const { return m_GraphicsQueue; }
			VkQueue GetPresentQueue() const { return m_PresentQueue; }
			VkSurfaceKHR GetSurface() const { return m_Surface; }
			VmaAllocator GetAllocator() { return m_Allocator; }

		private:

			void CreateInstance();
			void SetupDebugMessenger();
			void CreateSurface(GLFWwindow* window);
			void PickPhysicalDevice();
			void CreateLogicalDevice();
			void CreateVMAllocator();

			bool IsDeviceSuitable(VkPhysicalDevice device);
			bool IsSwapchainAdequate(const SwapchainSupportDetails& swapchainSupport);
			bool CheckDeviceExtentionSupport(VkPhysicalDevice device);

			std::vector<const char*> GetRequiredExtensions() const;
			bool CheckValidationLayerSupport();
			void PopulateDebugMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT& createInfo);

			const std::vector<const char*> VALIDATION_LAYERS = { "VK_LAYER_KHRONOS_validation" };
			const std::vector<const char*> DEVICE_EXTENSIONS = { VK_KHR_SWAPCHAIN_EXTENSION_NAME, "VK_EXT_vertex_input_dynamic_state" };

			VkInstance m_Instance{};
			VkDevice m_Device{};
			VkPhysicalDevice m_PhysicalDevice = VK_NULL_HANDLE;
			VkQueue m_GraphicsQueue{};
			VkQueue m_PresentQueue{};
			VkSurfaceKHR m_Surface{};


			VmaAllocator m_Allocator{};

#ifdef _DEBUG
			bool m_EnableValidationLayers = true;
#else
			bool m_EnableValidationLayers = false;
#endif

			VkDebugUtilsMessengerEXT m_DebugMessenger{};

		};
	}
}