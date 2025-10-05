#pragma once
#ifndef VK_USE_PLATFORM_WIN32_KHR
#define VK_USE_PLATFORM_WIN32_KHR
#endif

#ifndef GLFW_INCLUDE_VULKAN
#define GLFW_INCLUDE_VULKAN
#endif

#include <GLFW/glfw3.h>
#include <stdexcept>

#include "VulkanContext.h"
#include "Pipeline.h"
#include "DescriptorManager.h"
#include "Camera.h"
#include "Renderer.h"

namespace vkr
{
    class Renderer;
    struct ColorAttachment;

    class LightingPass
    {
    public:

        void Render(VkCommandBuffer cmd, uint32_t frameIdx);
        void Init(Context::VulkanContext* context, Renderer* renderer, Pipeline* pipeline, ColorAttachment* blitAttachment, std::vector<ColorAttachment*> attachments);

        void Cleanup();
    private:
        void BeginPass(VkCommandBuffer cmd);
        void CreateDescriptorSets();
        void UpdatePushConstants(VkCommandBuffer cmd);
        void Bind(VkCommandBuffer cmd, uint32_t frameIndex);


        Context::VulkanContext* m_Context;
        Pipeline* m_Pipeline;
        Renderer* m_Renderer;

        std::array<VkDescriptorSet, MAX_FRAMES_IN_FLIGHT> m_ColorDescriptorSets;
		std::array<VkDescriptorSet, MAX_FRAMES_IN_FLIGHT> m_GlobalDescriptorSets;
        VkDescriptorPool m_ColorDescriptorPool;
        VkDescriptorPool m_GlobalDescriptorPool;

        ColorAttachment* m_BlitAttachment;

        ColorAttachment* m_AlbedoAttachment;
        ColorAttachment* m_NormalAttachment;
        ColorAttachment* m_MaterialAttachment;
        ColorAttachment* m_DepthAttachment;
    };
}