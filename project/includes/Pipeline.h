#pragma once
#ifndef VK_USE_PLATFORM_WIN32_KHR
	#define VK_USE_PLATFORM_WIN32_KHR
#endif
#ifndef GLFW_INCLUDE_VULKAN
	#define GLFW_INCLUDE_VULKAN
#endif
#include <GLFW/glfw3.h>

#include <vector>
#include <array>

#include "Helpers.h"
#include "DescriptorManager.h"

namespace vkr
{
	namespace Context
	{
		class VulkanContext;
	}

	class Renderer;

	enum class PipelineType
	{
		Fullpass,
		GPass,
		DepthPrepass,
		BlitPass
	};

	class Pipeline final
	{
	public:
		Pipeline(Context::VulkanContext* context, Renderer* renderer, const std::string& vertPath, const std::string& fragPath, PipelineType type);
		~Pipeline();

		VkPipeline GetGraphicsPipeline() const { return m_GraphicsPipeline; }
		VkPipelineLayout GetPipelineLayout() const { return m_PipelineLayout; }

		void Bind(VkCommandBuffer& commandBuffer);

		// Get the pipeline-specific set index for a global set type
		uint32_t GetSetIndex(descriptors::DescriptorSetType setType) const 
		{
			for (uint32_t i = 0; i < m_UsedSets.size(); i++) {
				if (m_UsedSets[i] == setType) return i;
			}
			throw std::runtime_error("Set type not used in this pipeline");
		}
	private:

		void CreatePipelineLayout();
		void CreateGraphicsPipeline(Renderer* renderer, const std::string& vertPath, const std::string& fragPath);


		VkShaderModule CreateShaderModule(const std::vector<char>& code) const;

		std::vector<char> ReadShaderFile(const std::string& filename);

		VkPipelineLayout m_PipelineLayout{};
		VkPipeline m_GraphicsPipeline{};

		Context::VulkanContext* m_Context{};

		std::vector<descriptors::DescriptorSetType> m_UsedSets{};

		PipelineType m_Type{};

	};
}