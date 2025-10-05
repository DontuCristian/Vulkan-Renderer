#pragma once
#include "GlobalLoadedFuncs.h"

#include <vector>
#include <array>

#include "Helpers.h"
#include "Pipeline.h"

#include "glm/glm.hpp"

namespace vkr
{
	//Forward declarations
	class BlitPass;
	class GBufferPass;
	class DepthPrepass;
	class LightingPass;

	const int MAX_FRAMES_IN_FLIGHT{ 3 };

	struct UniformBufferObject {
		glm::mat4 view;
		glm::mat4 proj;
		glm::vec3 pos;
	};

	// Forward declaration
	namespace Context
	{
		class VulkanContext;
		struct SwapchainSupportDetails;
	}
	class Camera;


	struct ColorAttachment
	{
		ColorAttachment() = default;

		ColorAttachment(
			uint32_t width,
			uint32_t height,
			VkFormat format,
			VkImageUsageFlags usage,
			VkImageAspectFlags aspectMask,
			VkCommandPool commandPool,
			Context::VulkanContext* deviceContext,
			VkImageLayout layout);

		VkImage Image;
		VmaAllocation Allocation;
		VkImageView View;
		VkFormat Format;
		VkSampler Sampler;
	};

	// Renderer class
	class Renderer final
	{
	public:
		Renderer() = default;
		~Renderer() = default;
		void Init(GLFWwindow* window, Context::VulkanContext* context);
		void CreatePipeline(Pipeline* pipeline, PipelineType type);
		void Cleanup();

		int BeginFrame();
		void EndFrame();
		void BeginDepthPrepass();
		void BeginGBufferPass();
		void EndGBufferPass();
		void EndDepthPrepass();

		void RenderFullScreenPass();
		void RenderBlitPass(Camera* cam);

		VkCommandPool GetCommandPool() const { return m_CommandPool; }
		VkCommandBuffer GetCurrentCommandBuffer() const { return m_CommandBuffers[m_CurrentFrame]; }
		std::array<VkBuffer, MAX_FRAMES_IN_FLIGHT>& GetUniformBuffers() { return m_UniformBuffers; }
		VkFormat* GetSwapchainImageFormat() { return &m_SwapchainImageFormat; }
		VkExtent2D GetSwapchainExtent() const { return m_SwapchainExtent; }
		VkImageView GetSwapchainImageView() const { return m_SwapchainImageViews[m_ImageIndex]; }
		Pipeline* GetPipeline(PipelineType type) const;

		void UpdateUniformBuffer(const Camera& camera);
		VkFormat FindDepthFormat();

	private:
		void CreateSwapchain();
		void RecreateSwapchain();
		void CleanupSwapchain();
		void CreateImageViews();;
		void GBufferAttachments();
		void CreateCommandPool();
		void CreateUniformBuffers();
		void CreateCommandBuffer();
		void CreateSyncObjects();

		VkExtent2D ChooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities);
		VkPresentModeKHR ChooseSwapPresentMode(const std::vector<VkPresentModeKHR>& availablePresentModes);
		VkSurfaceFormatKHR ChooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& availableFormats);

		VkSwapchainKHR m_Swapchain{};
		VkFormat m_SwapchainImageFormat{};
		VkExtent2D m_SwapchainExtent{};

		std::vector<VkImage> m_SwapchainImages{};
		std::vector<VkImageView> m_SwapchainImageViews{};

		VkCommandPool m_CommandPool{};
		std::array<VkCommandBuffer, MAX_FRAMES_IN_FLIGHT> m_CommandBuffers{};

		ColorAttachment m_AlbedoAttachment{};
		ColorAttachment m_NormalAttachment{};
		ColorAttachment m_MaterialAttachment{};
		ColorAttachment m_DepthAttachment{};
		ColorAttachment m_BlitAttachment{};

		std::array<VkSemaphore, MAX_FRAMES_IN_FLIGHT> m_ImageAvailableSemaphores{};
		std::array<VkSemaphore, MAX_FRAMES_IN_FLIGHT> m_RenderFinishedSemaphores{};
		std::array<VkFence, MAX_FRAMES_IN_FLIGHT> m_InFlightFences{};

		std::array<VkBuffer, MAX_FRAMES_IN_FLIGHT> m_UniformBuffers{};
		std::array<void*, MAX_FRAMES_IN_FLIGHT> m_UniformBuffersMapped{};
		std::array<VmaAllocation, MAX_FRAMES_IN_FLIGHT> m_UniformBuffersAllocations{};

		Context::VulkanContext* m_Context{};
		GLFWwindow* m_Window{};

		uint32_t m_CurrentFrame{};
		uint32_t m_ImageIndex{};

		Pipeline* m_GPassPipeline{};
		Pipeline* m_DepthPrepassPipeline{};
		Pipeline* m_FullpassPipeline{};
		Pipeline* m_BlitPipeline{};

		BlitPass* m_BlitPass{};
		GBufferPass* m_GBufferPass{};
		DepthPrepass* m_DepthPrepass{};
		LightingPass* m_LightingPass{};
	};
}