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

namespace vkr
{
	class Renderer;
	struct ColorAttachment;

    class BlitPass
    {
    public:

        void Render(VkCommandBuffer cmd, uint32_t frameIdx, const CamConstant& cam);
        void Init(Context::VulkanContext* context, Renderer* renderer, Pipeline* pipeline, ColorAttachment* attachment);

        void Cleanup();

    private:
        void BeginPass(VkCommandBuffer cmd);
        void CreateDescriptorSets();
        void UpdatePushConstants(VkCommandBuffer cmd, const CamConstant& cam);
        void Bind(VkCommandBuffer cmd, uint32_t frameIndex);


        Context::VulkanContext* m_Context;
        Pipeline* m_Pipeline;
		Renderer* m_Renderer;
        std::vector<VkDescriptorSet> m_DescriptorSets;
		VkDescriptorPool m_DescriptorPool;

		ColorAttachment* m_BlitAttachment;
    };
}