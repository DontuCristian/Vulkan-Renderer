#include "DepthPrepass.h"
#include "Renderer.h"
#include "DescriptorManager.h"
#include "Light.h"

void vkr::DepthPrepass::Init(Context::VulkanContext* context, Renderer* renderer, Pipeline* pipeline, ColorAttachment* attachment)
{
	m_Context = context;
	m_Renderer =renderer;
	m_Pipeline =pipeline;


	m_DepthAttachment = attachment;

	CreateDescriptorSets();
}

void vkr::DepthPrepass::Cleanup()
{
	if (m_DescriptorPool != VK_NULL_HANDLE)
	{
		vkDestroyDescriptorPool(m_Context->GetDevice(), m_DescriptorPool, nullptr);
	}
}

void vkr::DepthPrepass::BeginPass(VkCommandBuffer cmd, uint32_t frameIdx)
{
	m_Pipeline->Bind(cmd);

	VkRenderingAttachmentInfo depthAttachment{};
	depthAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
	depthAttachment.imageView = m_DepthAttachment->View;
	depthAttachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
	depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	depthAttachment.clearValue.depthStencil = { 1.0f, 0 };

	VkRenderingInfo renderInfo{};
	renderInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
	renderInfo.renderArea.offset = { 0, 0 };
	renderInfo.renderArea.extent = m_Renderer->GetSwapchainExtent();
	renderInfo.layerCount = 1;
	renderInfo.colorAttachmentCount = 0; // No color!
	renderInfo.pDepthAttachment = &depthAttachment;

	VkViewport viewport{};
	viewport.x = 0.0f;
	viewport.y = 0.0f;
	viewport.width = static_cast<float>(m_Renderer->GetSwapchainExtent().width);
	viewport.height = static_cast<float>(m_Renderer->GetSwapchainExtent().height);
	viewport.minDepth = 0.0f;
	viewport.maxDepth = 1.0f;

	VkRect2D scissor{};
	scissor.offset = { 0, 0 };
	scissor.extent = m_Renderer->GetSwapchainExtent();

	vkCmdSetViewport(cmd, 0, 1, &viewport);
	vkCmdSetScissor(cmd, 0, 1, &scissor);

	vkCmdBeginRendering(cmd, &renderInfo);

	vkCmdBindDescriptorSets(
		cmd,
		VK_PIPELINE_BIND_POINT_GRAPHICS,
		m_Pipeline->GetPipelineLayout(),
		0,
		1, &m_DescriptorSets[frameIdx],
		0, nullptr
	);
}

void vkr::DepthPrepass::EndPass(VkCommandBuffer cmd)
{
	vkCmdEndRendering(cmd);
}

void vkr::DepthPrepass::CreateDescriptorSets()
{
	auto& dm = descriptors::DescriptorManager::GetInstance();
	// Create descriptor pool
	std::vector<VkDescriptorPoolSize> poolSizes{
		{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, MAX_FRAMES_IN_FLIGHT},
		{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, MAX_FRAMES_IN_FLIGHT}
	};

	m_DescriptorPool = dm.CreatePool(poolSizes, MAX_FRAMES_IN_FLIGHT);

	for (int idx{}; idx < MAX_FRAMES_IN_FLIGHT; ++idx)
	{
		m_DescriptorSets[idx] = dm.AllocateSet(m_DescriptorPool, descriptors::DescriptorSetType::SET_GLOBAL);

		// Binding 1: Camera UBO
		VkDescriptorBufferInfo cameraUBO{};
		cameraUBO.buffer = m_Renderer->GetUniformBuffers()[idx];
		cameraUBO.offset = 0;
		cameraUBO.range = sizeof(vkr::UniformBufferObject);

		// Binding 2: Light SSBO
		VkDescriptorBufferInfo lightSSBO{};
		lightSSBO.buffer = LightManager::GetInstance().GetLightSSBO();
		lightSSBO.offset = 0;
		lightSSBO.range = sizeof(vkr::LightData) * MAX_LIGHTS;

		std::vector<VkWriteDescriptorSet> writes =
		{
			dm.CreateBufferWrite(m_DescriptorSets[idx], 0,
							  VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
							  &cameraUBO),
			dm.CreateBufferWrite(m_DescriptorSets[idx], 1,
							  VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
							  &lightSSBO)
		};

		dm.UpdateSet(writes);
	}
}