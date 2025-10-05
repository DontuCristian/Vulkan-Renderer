#pragma once
#ifndef VK_USE_PLATFORM_WIN32_KHR
#define VK_USE_PLATFORM_WIN32_KHR
#endif

#ifndef GLFW_INCLUDE_VULKAN
#define GLFW_INCLUDE_VULKAN
#endif

#include <GLFW/glfw3.h>
#include <stdexcept>
#include <array>

#include "VulkanContext.h"
#include "Pipeline.h"
#include "DescriptorManager.h"
#include "Camera.h"
#include "Renderer.h"

namespace vkr
{
    class Renderer;
    struct ColorAttachment;

    class GBufferPass
    {
    public:

        void Init(Context::VulkanContext* context, Renderer* renderer, Pipeline* pipeline, std::vector<ColorAttachment*>& attachments);
        void BeginPass(VkCommandBuffer cmd, uint32_t frameIdx);
		void EndPass(VkCommandBuffer cmd);

		void Cleanup();

    private:

        void CreateDescriptorSets();

        Context::VulkanContext* m_Context;
        Pipeline* m_Pipeline;
        Renderer* m_Renderer;

		std::array<VkDescriptorSet, MAX_FRAMES_IN_FLIGHT> m_DescriptorSets;
		VkDescriptorPool m_DescriptorPool;

        ColorAttachment* m_AlbedoAttachment;
        ColorAttachment* m_NormalAttachment;
        ColorAttachment* m_MaterialAttachment;
        ColorAttachment* m_DepthAttachment;
    };
}