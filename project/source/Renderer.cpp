#pragma once
#include "Renderer.h"
#include "VulkanContext.h"
#include "Camera.h"
#include "Mesh.h"
#include "Light.h"
#include "Helpers.h"
#include "BlitPass.h"
#include "GBufferPass.h"
#include "DepthPrepass.h"
#include "LightingPass.h"

#include <iostream>
#include <stdexcept>
#include <array>
#include <algorithm>
#include <chrono>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>

//GBufferAttachment constructor
vkr::ColorAttachment::ColorAttachment(
	uint32_t width,
	uint32_t height,
	VkFormat format,
	VkImageUsageFlags usage,
	VkImageAspectFlags aspectMask,
	VkCommandPool commandPool,
	Context::VulkanContext* context,
	VkImageLayout layout)
	: Format(format)
{
	CreateImage(
		width,
		height,
		format,
		VK_IMAGE_TILING_OPTIMAL,
		usage,
		VMA_MEMORY_USAGE_GPU_ONLY,
		Image,
		Allocation,
		context->GetAllocator());

	View = CreateImageView(Image, format, aspectMask, context->GetDevice());

	// Transition layout
	TransitionImageLayout(
		Image,
		format,
		VK_IMAGE_LAYOUT_UNDEFINED,
		layout,
		commandPool,
		context->GetDevice(),
		context->GetGraphicsQueue());

	VkSamplerCreateInfo samplerInfo{};

	samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
	samplerInfo.magFilter = VK_FILTER_LINEAR;
	samplerInfo.minFilter = VK_FILTER_LINEAR;
	samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
	samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
	samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
	samplerInfo.anisotropyEnable = VK_TRUE;

	VkPhysicalDeviceProperties properties{};
	vkGetPhysicalDeviceProperties(context->GetPhysicalDevice(), &properties);

	samplerInfo.maxAnisotropy = properties.limits.maxSamplerAnisotropy;
	samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
	samplerInfo.unnormalizedCoordinates = VK_FALSE;
	samplerInfo.compareEnable = VK_FALSE;
	samplerInfo.compareOp = VK_COMPARE_OP_ALWAYS;
	samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
	samplerInfo.mipLodBias = 0.0f;
	samplerInfo.minLod = 0.0f;
	samplerInfo.maxLod = 0.0f;

	VkResult result = vkCreateSampler(context->GetDevice(), &samplerInfo, nullptr, &Sampler);

	if (result != VK_SUCCESS)
	{
		throw std::runtime_error("Failed to create texture sampler!");
	}

}

void vkr::Renderer::Init(GLFWwindow* window, Context::VulkanContext* context)
{
	m_Context = context;
	m_Window = window;
	CreateSwapchain();
	CreateImageViews();
	CreateCommandPool();
	GBufferAttachments();
	CreateUniformBuffers();
	CreateCommandBuffer();
	CreateSyncObjects();

	LightManager::GetInstance().Init(m_Context);

	auto& dm = descriptors::DescriptorManager::GetInstance();

	//Set 0
	std::vector<VkDescriptorSetLayoutBinding> globalBindings =
	{
		{ 0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
		{ 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr }
	};

	dm.CreateSetLayout(descriptors::DescriptorSetType::SET_GLOBAL, globalBindings);

	//Set 1
	std::vector<VkDescriptorSetLayoutBinding> matBindings =
	{
		{ 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
		{ 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr },
		{ 2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr }
	};

	dm.CreateSetLayout(descriptors::DescriptorSetType::SET_MATERIAL, matBindings);

	//Set 2
	std::vector<VkDescriptorSetLayoutBinding> lightBindings =
	{
		{ 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
		{ 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr },
		{ 2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr },
		{ 3, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr }
	};

	dm.CreateSetLayout(descriptors::DescriptorSetType::SET_LIGTHING_PASS, lightBindings);

	//Set 3
	std::vector<VkDescriptorSetLayoutBinding> bindings = 
	{
		{0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}
	};

	dm.CreateSetLayout(descriptors::DescriptorSetType::SET_BLIT_PASS, bindings);


}


void vkr::Renderer::Cleanup()
{
	// Cleanup swapchain - related resources
	CleanupSwapchain();

	m_BlitPass->Cleanup();
	m_GBufferPass->Cleanup();
	m_DepthPrepass->Cleanup();
	m_LightingPass->Cleanup();

	// Destroy synchronization objects
	for (size_t frame = 0; frame < MAX_FRAMES_IN_FLIGHT; frame++) {
		vkDestroySemaphore(m_Context->GetDevice(), m_ImageAvailableSemaphores[frame], nullptr);
		vkDestroySemaphore(m_Context->GetDevice(), m_RenderFinishedSemaphores[frame], nullptr);
		vkDestroyFence(m_Context->GetDevice(), m_InFlightFences[frame], nullptr);
	}

	for (size_t i = 0; i < 2; ++i) {
		vmaUnmapMemory(m_Context->GetAllocator(), m_UniformBuffersAllocations[i]);
		vmaDestroyBuffer(m_Context->GetAllocator(), m_UniformBuffers[i], m_UniformBuffersAllocations[i]);
	}

	// Free command buffers
	vkFreeCommandBuffers(m_Context->GetDevice(), m_CommandPool, static_cast<uint32_t>(m_CommandBuffers.size()), m_CommandBuffers.data());

	// Destroy command pool
	vkDestroyCommandPool(m_Context->GetDevice(), m_CommandPool, nullptr);
}

void vkr::Renderer::UpdateUniformBuffer(const Camera& camera)
{
	static auto startTime = std::chrono::high_resolution_clock::now();

	auto currentTime = std::chrono::high_resolution_clock::now();
	float time = std::chrono::duration<float>(currentTime - startTime).count();

	UniformBufferObject ubo{};
	ubo.view = camera.ViewMatrix();
	ubo.proj = camera.ProjMatrix(static_cast<float>(m_SwapchainExtent.width) / m_SwapchainExtent.height);
	ubo.pos = camera.Position();

	

	ubo.proj[1][1] *= -1;

	memcpy(m_UniformBuffersMapped[m_CurrentFrame], &ubo, sizeof(ubo));
}

int vkr::Renderer::BeginFrame()
{
	vkWaitForFences(m_Context->GetDevice(), 1, &m_InFlightFences[m_CurrentFrame], VK_TRUE, UINT64_MAX);

	VkResult result = vkAcquireNextImageKHR(
		m_Context->GetDevice(),
		m_Swapchain,
		UINT64_MAX,
		m_ImageAvailableSemaphores[m_CurrentFrame],
		VK_NULL_HANDLE,
		&m_ImageIndex
	);

	if (result == VK_ERROR_OUT_OF_DATE_KHR) {
		RecreateSwapchain();
		return -1; // signal that swapchain was recreated, skip this frame
	}
	else if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) 
	{
		throw std::runtime_error("Failed to acquire swapchain image!");
	}

	vkResetFences(m_Context->GetDevice(), 1, &m_InFlightFences[m_CurrentFrame]);
	vkResetCommandBuffer(m_CommandBuffers[m_CurrentFrame], 0);

	// Begin recording the command buffer
	VkCommandBufferBeginInfo beginInfo{};
	beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

	if (vkBeginCommandBuffer(m_CommandBuffers[m_CurrentFrame], &beginInfo) != VK_SUCCESS) {
		throw std::runtime_error("Failed to begin recording command buffer!");
	}

	VkViewport viewport{};
	viewport.x = 0.0f;
	viewport.y = 0.0f;
	viewport.width = static_cast<float>(m_SwapchainExtent.width);
	viewport.height = static_cast<float>(m_SwapchainExtent.height);
	viewport.minDepth = 0.0f;
	viewport.maxDepth = 1.0f;

	VkRect2D scissor{};
	scissor.offset = { 0, 0 };
	scissor.extent = m_SwapchainExtent;

	vkCmdSetViewport(m_CommandBuffers[m_CurrentFrame], 0, 1, &viewport);
	vkCmdSetScissor(m_CommandBuffers[m_CurrentFrame], 0, 1, &scissor);

	InsertMemoryBarrier(
		m_SwapchainImages[m_ImageIndex],
		VK_IMAGE_LAYOUT_UNDEFINED,
		VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
		VK_IMAGE_ASPECT_COLOR_BIT,
		VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
		VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
		0,
		VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
		m_CommandBuffers[m_CurrentFrame]);

	return m_CurrentFrame;
}



void vkr::Renderer::EndFrame()
{
	InsertMemoryBarrier(
		m_SwapchainImages[m_ImageIndex],
		VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 
		VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
		VK_IMAGE_ASPECT_COLOR_BIT,
		VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
		VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
		VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
		0,
		m_CommandBuffers[m_CurrentFrame]);

	if (vkEndCommandBuffer(m_CommandBuffers[m_CurrentFrame]) != VK_SUCCESS) {
		throw std::runtime_error("Failed to record command buffer!");
	}

	// Submit command buffer
	VkCommandBufferSubmitInfo commandBufferInfo{};
	commandBufferInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
	commandBufferInfo.commandBuffer = m_CommandBuffers[m_CurrentFrame];

	// Submit command buffer
	VkSemaphoreSubmitInfoKHR waitSemaphoreSubmitInfo{};
	waitSemaphoreSubmitInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
	waitSemaphoreSubmitInfo.semaphore = m_ImageAvailableSemaphores[m_CurrentFrame];
	waitSemaphoreSubmitInfo.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT_KHR;

	// Note this is allowing a stage to set the signal operation
	VkSemaphoreSubmitInfoKHR signalSemaphoreSubmitInfo{};
	signalSemaphoreSubmitInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
	signalSemaphoreSubmitInfo.semaphore = m_RenderFinishedSemaphores[m_CurrentFrame];
	signalSemaphoreSubmitInfo.stageMask = VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT_KHR; // when to signal semaphore

	VkSubmitInfo2 submitInfo2{};
	submitInfo2.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
	submitInfo2.commandBufferInfoCount = 1;
	submitInfo2.pCommandBufferInfos = &commandBufferInfo;
	submitInfo2.waitSemaphoreInfoCount = 1;
	submitInfo2.pWaitSemaphoreInfos = &waitSemaphoreSubmitInfo;
	submitInfo2.signalSemaphoreInfoCount = 1;
	submitInfo2.pSignalSemaphoreInfos = &signalSemaphoreSubmitInfo;


	if (vkQueueSubmit2(m_Context->GetGraphicsQueue(), 1, &submitInfo2, m_InFlightFences[m_CurrentFrame]) != VK_SUCCESS)
	{
		throw std::runtime_error("Failed to submit draw command buffer with vkQueueSubmit2!");
	}

	

	// Present swapchain
	VkPresentInfoKHR presentInfo{};
	presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
	presentInfo.waitSemaphoreCount = 1;
	presentInfo.pWaitSemaphores = &m_RenderFinishedSemaphores[m_CurrentFrame];

	VkSwapchainKHR swapChains[] = { m_Swapchain };
	presentInfo.swapchainCount = 1;
	presentInfo.pSwapchains = swapChains;
	presentInfo.pImageIndices = &m_ImageIndex;

	VkResult result = vkQueuePresentKHR(m_Context->GetPresentQueue(), &presentInfo);

	if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR) 
	{
		RecreateSwapchain();
	}
	else if (result != VK_SUCCESS) {
		throw std::runtime_error("Failed to present swapchain image!");
	}

	m_CurrentFrame = (m_CurrentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
}

void vkr::Renderer::BeginDepthPrepass()
{
	m_DepthPrepass->BeginPass(m_CommandBuffers[m_CurrentFrame], m_CurrentFrame);
}
void vkr::Renderer::BeginGBufferPass()
{
	m_GBufferPass->BeginPass(m_CommandBuffers[m_CurrentFrame],m_CurrentFrame);
}

void vkr::Renderer::EndGBufferPass()
{
	m_GBufferPass->EndPass(m_CommandBuffers[m_CurrentFrame]);
}

void vkr::Renderer::EndDepthPrepass()
{
	m_DepthPrepass->EndPass(m_CommandBuffers[m_CurrentFrame]);
}

void vkr::Renderer::RenderFullScreenPass()
{
	if (m_FullpassPipeline)
	{
		m_LightingPass->Render(m_CommandBuffers[m_CurrentFrame], m_CurrentFrame);
	}
}

void vkr::Renderer::RenderBlitPass(Camera* camera)
{
	if (m_BlitPipeline)
	{
		vkr::CamConstant cam{};
		cam.Aperture = camera->Aperture;
		cam.ShutterSpeed = camera->ShutterSpeed;
		cam.ISO = camera->ISO;

		m_BlitPass->Render(m_CommandBuffers[m_CurrentFrame],m_CurrentFrame,cam);
	}
}

void vkr::Renderer::CreateSwapchain()
{
	Context::SwapchainSupportDetails swapchainSupport = m_Context->QuerySwapchainSupport(m_Context->GetPhysicalDevice());

	VkSurfaceFormatKHR surfaceFormat = ChooseSwapSurfaceFormat(swapchainSupport.formats);
	VkPresentModeKHR presentMode = ChooseSwapPresentMode(swapchainSupport.presentModes);
	VkExtent2D extent = ChooseSwapExtent(swapchainSupport.capabilities);

	uint32_t imageCount = swapchainSupport.capabilities.minImageCount + 1;

	if (swapchainSupport.capabilities.maxImageCount > 0)
	{
		imageCount = std::clamp(imageCount, swapchainSupport.capabilities.minImageCount + 1, swapchainSupport.capabilities.maxImageCount);
	}

	VkSwapchainCreateInfoKHR createInfo{};
	createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
	createInfo.surface = m_Context->GetSurface();
	createInfo.minImageCount = imageCount;
	createInfo.imageFormat = surfaceFormat.format;
	createInfo.imageColorSpace = surfaceFormat.colorSpace;
	createInfo.imageExtent = extent;
	createInfo.imageArrayLayers = 1;
	createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

	Context::QueueFamilyIndices indices = m_Context->FindQueueFamilies(m_Context->GetPhysicalDevice());
	uint32_t queueFamilyIndices[] = { indices.graphicsFamily.value(), indices.presentFamily.value() };

	if (indices.graphicsFamily != indices.presentFamily) 
	{
		createInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
		createInfo.queueFamilyIndexCount = 2;
		createInfo.pQueueFamilyIndices = queueFamilyIndices;
	}
	else {
		createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
		createInfo.queueFamilyIndexCount = 0; // Optional
		createInfo.pQueueFamilyIndices = nullptr; // Optional
	}
	createInfo.preTransform = swapchainSupport.capabilities.currentTransform;
	createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
	createInfo.presentMode = presentMode;
	createInfo.clipped = VK_TRUE;
	createInfo.oldSwapchain = VK_NULL_HANDLE;

	VkResult result = vkCreateSwapchainKHR(m_Context->GetDevice(), &createInfo, nullptr, &m_Swapchain);

	if (result != VK_SUCCESS)
	{
		throw std::runtime_error("Failed to create a swapchain!");
	}

	vkGetSwapchainImagesKHR(m_Context->GetDevice(), m_Swapchain, &imageCount, nullptr);
	m_SwapchainImages.resize(imageCount);
	vkGetSwapchainImagesKHR(m_Context->GetDevice(), m_Swapchain, &imageCount, m_SwapchainImages.data());

	m_SwapchainExtent = extent;
	m_SwapchainImageFormat = surfaceFormat.format;
}

void vkr::Renderer::RecreateSwapchain()
{
	int width = 0, height = 0;
	glfwGetFramebufferSize(m_Window, &width, &height);
	while (width == 0 || height == 0) {
		glfwGetFramebufferSize(m_Window, &width, &height);
		glfwWaitEvents();
	}

	vkDeviceWaitIdle(m_Context->GetDevice());

	CleanupSwapchain();

	CreateSwapchain();
	CreateImageViews();
	GBufferAttachments();

}

void vkr::Renderer::CleanupSwapchain()
{
	// Destroy image views
	for (size_t i = 0; i < m_SwapchainImageViews.size(); i++) {
		vkDestroyImageView(m_Context->GetDevice(), m_SwapchainImageViews[i], nullptr);
	}

	vkDestroySwapchainKHR(m_Context->GetDevice(), m_Swapchain, nullptr);
}

void vkr::Renderer::CreateImageViews()
{
	m_SwapchainImageViews.resize(m_SwapchainImages.size());

	for (size_t idx{}; idx < m_SwapchainImages.size(); idx++)
	{
		VkImageView view = CreateImageView(m_SwapchainImages[idx], m_SwapchainImageFormat, VK_IMAGE_ASPECT_COLOR_BIT, m_Context->GetDevice());
		m_SwapchainImageViews[idx] = view;
	}
}

void vkr::Renderer::GBufferAttachments()
{

	m_AlbedoAttachment = ColorAttachment(
		m_SwapchainExtent.width,
		m_SwapchainExtent.height,
		VK_FORMAT_R8G8B8A8_SRGB,
		VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
		VK_IMAGE_ASPECT_COLOR_BIT,
		m_CommandPool,
		m_Context,
		VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
	
	m_NormalAttachment = ColorAttachment(
		m_SwapchainExtent.width,
		m_SwapchainExtent.height,
		VK_FORMAT_R8G8B8A8_UNORM,
		VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
		VK_IMAGE_ASPECT_COLOR_BIT,
		m_CommandPool,
		m_Context,
		VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
	
	m_MaterialAttachment = ColorAttachment(
		m_SwapchainExtent.width,
		m_SwapchainExtent.height,
		VK_FORMAT_R8G8B8A8_SRGB,
		VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
		VK_IMAGE_ASPECT_COLOR_BIT,
		m_CommandPool,
		m_Context,
		VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
	
	m_DepthAttachment = ColorAttachment(
		m_SwapchainExtent.width,
		m_SwapchainExtent.height,
		FindDepthFormat(),
		VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
		VK_IMAGE_ASPECT_DEPTH_BIT,
		m_CommandPool,
		m_Context,
		VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);

	m_BlitAttachment = ColorAttachment(
		m_SwapchainExtent.width,
		m_SwapchainExtent.height,
		VK_FORMAT_R32G32B32A32_SFLOAT,
		VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
		VK_IMAGE_ASPECT_COLOR_BIT,
		m_CommandPool,
		m_Context,
		VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
}

void vkr::Renderer::CreateCommandPool()
{
	Context::QueueFamilyIndices queueFamilyIndices = m_Context->FindQueueFamilies(m_Context->GetPhysicalDevice());

	VkCommandPoolCreateInfo poolInfo{};
	poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
	poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
	poolInfo.queueFamilyIndex = queueFamilyIndices.graphicsFamily.value();

	VkResult result = vkCreateCommandPool(m_Context->GetDevice(), &poolInfo, nullptr, &m_CommandPool);

	if (result != VK_SUCCESS)
	{
		throw std::runtime_error("Failed to create command pool");
	}
}

void vkr::Renderer::CreateUniformBuffers() 
{
	VkDeviceSize bufferSize = sizeof(UniformBufferObject);

	for (size_t buffer = 0; buffer < MAX_FRAMES_IN_FLIGHT; buffer++) {
		CreateBuffer(bufferSize, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, VMA_MEMORY_USAGE_CPU_TO_GPU, m_UniformBuffers[buffer], m_UniformBuffersAllocations[buffer], m_Context->GetAllocator());

		// Map the buffer memory
		vmaMapMemory(m_Context->GetAllocator(), m_UniformBuffersAllocations[buffer], &m_UniformBuffersMapped[buffer]);
	}
}


void vkr::Renderer::CreateCommandBuffer()
{
	VkCommandBufferAllocateInfo allocInfo{};
	allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
	allocInfo.commandPool = m_CommandPool;
	allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
	allocInfo.commandBufferCount = static_cast<uint32_t>(m_CommandBuffers.size());

	VkResult result = vkAllocateCommandBuffers(m_Context->GetDevice(), &allocInfo, m_CommandBuffers.data());

	if (result != VK_SUCCESS)
	{
		throw std::runtime_error("Failed to allocate command buffers!");
	}
}

void vkr::Renderer::CreateSyncObjects()
{
	VkSemaphoreCreateInfo semaphoreInfo{};
	semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

	VkFenceCreateInfo fenceInfo{};
	fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
	fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

	for (size_t frame = 0; frame < MAX_FRAMES_IN_FLIGHT; frame++)
	{
		VkResult result = vkCreateSemaphore(m_Context->GetDevice(), &semaphoreInfo, nullptr, &m_ImageAvailableSemaphores[frame]);

		if (result != VK_SUCCESS)
		{
			throw std::runtime_error("Failed to create ImageAvailable Semaphore");
		}

		result = vkCreateSemaphore(m_Context->GetDevice(), &semaphoreInfo, nullptr, &m_RenderFinishedSemaphores[frame]);

		if (result != VK_SUCCESS)
		{
			throw std::runtime_error("Failed to create RenderFinished Semaphore");
		}

		result = vkCreateFence(m_Context->GetDevice(), &fenceInfo, nullptr, &m_InFlightFences[frame]);

		if (result != VK_SUCCESS)
		{
			throw std::runtime_error("Failed to create fence");
		}
	}
}


VkSurfaceFormatKHR vkr::Renderer::ChooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& availableFormats)
{
	for (const auto& availableFormat : availableFormats)
	{
		if (availableFormat.format == VK_FORMAT_R8G8B8A8_SRGB && availableFormat.colorSpace == VK_COLORSPACE_SRGB_NONLINEAR_KHR)
		{
			return availableFormat;
		}
	}

	//If that also fails then we could start ranking the available formats based on how "good" they are(Future Idea?) 
	//Settle with the first format that is specified.
	return availableFormats[0];
}

VkPresentModeKHR vkr::Renderer::ChooseSwapPresentMode(const std::vector<VkPresentModeKHR>& availablePresentModes)
{
	for (const auto& availablePresentMode : availablePresentModes) {
		if (availablePresentMode == VK_PRESENT_MODE_MAILBOX_KHR) {
			return availablePresentMode;
		}
	}

	//Falback mode
	return VK_PRESENT_MODE_FIFO_KHR;
}

VkExtent2D vkr::Renderer::ChooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities)
{
#undef max
	if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max()) {
#define max() ((() > ()) ? () : ()) 

		return capabilities.currentExtent;
	}
	else {
		int width, height;
		glfwGetFramebufferSize(m_Window, &width, &height);

		VkExtent2D actualExtent = {
			static_cast<uint32_t>(width),
			static_cast<uint32_t>(height)
		};

		actualExtent.width = std::clamp(actualExtent.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
		actualExtent.height = std::clamp(actualExtent.height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height);

		return actualExtent;
	}
}


VkFormat vkr::Renderer::FindDepthFormat()
{
	return FindSupportedFormat(
		{ VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT },
		VK_IMAGE_TILING_OPTIMAL,
		VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT,
		m_Context->GetPhysicalDevice()
	);
}

void vkr::Renderer::CreatePipeline(Pipeline* pipeline, PipelineType type)
{

	switch (type)
	{
	case vkr::PipelineType::Fullpass:
	{
		m_FullpassPipeline = pipeline;

		std::vector<vkr::ColorAttachment*> attachments = {
			&m_AlbedoAttachment,
			&m_NormalAttachment,
			&m_MaterialAttachment,
			&m_DepthAttachment
		};

		m_LightingPass = new LightingPass();
		m_LightingPass->Init(m_Context, this, m_FullpassPipeline, &m_BlitAttachment,attachments);
		break;
	}
	case vkr::PipelineType::GPass:
	{
		m_GPassPipeline = pipeline;

		m_GBufferPass = new GBufferPass();
		std::vector<vkr::ColorAttachment*> attachments = {
			&m_AlbedoAttachment,
			&m_NormalAttachment,
			&m_MaterialAttachment,
			&m_DepthAttachment
		};

		m_GBufferPass->Init(m_Context, this, m_GPassPipeline, attachments);
		break;
	}
	case vkr::PipelineType::DepthPrepass:
		m_DepthPrepassPipeline = pipeline;

		m_DepthPrepass = new DepthPrepass();
		m_DepthPrepass->Init(m_Context, this, m_DepthPrepassPipeline, &m_DepthAttachment);
		break;

	case vkr::PipelineType::BlitPass:
	{
		m_BlitPipeline = pipeline;

		m_BlitPass = new BlitPass();
		m_BlitPass->Init(m_Context, this, m_BlitPipeline, &m_BlitAttachment);
		break;
	}
	}

}

vkr::Pipeline* vkr::Renderer::GetPipeline(PipelineType type) const
{
	switch (type)
	{
	case vkr::PipelineType::Fullpass:
		return m_FullpassPipeline;
		break;
	case vkr::PipelineType::GPass:
		return m_GPassPipeline;
		break;
	case vkr::PipelineType::DepthPrepass:
		return m_DepthPrepassPipeline;
		break;
	case vkr::PipelineType::BlitPass:
		return m_BlitPipeline;
		break;
	default:
		throw std::runtime_error("Unknown pipeline type!");
	}
}
