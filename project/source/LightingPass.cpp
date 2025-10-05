#include "LightingPass.h"
#include "Renderer.h"
#include "Light.h"

void vkr::LightingPass::Init(Context::VulkanContext* context, Renderer* renderer, Pipeline* pipeline, ColorAttachment* blitAttachment, std::vector<ColorAttachment*> attachments)
{
	m_Context = context;
	m_Renderer = renderer;
	m_Pipeline = pipeline;

	m_BlitAttachment = blitAttachment;

	m_AlbedoAttachment = attachments[0];
	m_NormalAttachment = attachments[1];
	m_MaterialAttachment = attachments[2];
	m_DepthAttachment = attachments[3];

	CreateDescriptorSets();
}

void vkr::LightingPass::Cleanup()
{
	if (m_ColorDescriptorPool != VK_NULL_HANDLE)
	{
		vkDestroyDescriptorPool(m_Context->GetDevice(), m_ColorDescriptorPool, nullptr);
	}
	if (m_GlobalDescriptorPool != VK_NULL_HANDLE)
	{
		vkDestroyDescriptorPool(m_Context->GetDevice(), m_GlobalDescriptorPool, nullptr);
	}
}

void vkr::LightingPass::Render(VkCommandBuffer cmd, uint32_t frameIdx)
{
	InsertMemoryBarrier(
		m_BlitAttachment->Image,
		VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
		VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
		VK_IMAGE_ASPECT_COLOR_BIT,
		VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
		VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
		VK_ACCESS_SHADER_READ_BIT,
		VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
		cmd);

	BeginPass(cmd);

	LightManager::GetInstance().Update(cmd, frameIdx);

	Bind(cmd, frameIdx);

	// Fullscreen triangle draw
	vkCmdDraw(cmd, 3, 1, 0, 0);

	vkCmdEndRendering(cmd);

	for (auto& img : { m_AlbedoAttachment->Image, m_NormalAttachment->Image, m_MaterialAttachment->Image })
	{
		InsertMemoryBarrier(
			img,
			VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
			VK_IMAGE_ASPECT_COLOR_BIT,
			VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
			VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
			VK_ACCESS_SHADER_READ_BIT,
			VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
			cmd);
	}

	InsertMemoryBarrier(
		m_DepthAttachment->Image,
		VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
		VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
		VK_IMAGE_ASPECT_DEPTH_BIT,
		VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
		VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT,
		VK_ACCESS_SHADER_READ_BIT,
		VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
		cmd);


}

void vkr::LightingPass::BeginPass(VkCommandBuffer cmd)
{
	m_Pipeline->Bind(cmd);

	VkRenderingAttachmentInfo colorAttachment{};
	colorAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
	colorAttachment.imageView = m_BlitAttachment->View;
	colorAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
	colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	colorAttachment.clearValue.color = { {0.0f, 0.0f, 0.0f, 1.0f} };

	VkRenderingInfo renderInfo{};
	renderInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
	renderInfo.renderArea.offset = { 0, 0 };
	renderInfo.renderArea.extent = m_Renderer->GetSwapchainExtent();
	renderInfo.layerCount = 1;
	renderInfo.colorAttachmentCount = 1;
	renderInfo.pColorAttachments = &colorAttachment;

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
}

void vkr::LightingPass::CreateDescriptorSets()
{
	auto& dm = descriptors::DescriptorManager::GetInstance();

	// Color Descriptor Set
	std::vector<VkDescriptorPoolSize> matPoolSizes{ {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER , 4 * MAX_FRAMES_IN_FLIGHT} };

	// Create descriptor pool
	m_ColorDescriptorPool = dm.CreatePool(matPoolSizes, MAX_FRAMES_IN_FLIGHT);

	for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
	{
		m_ColorDescriptorSets[i] = dm.AllocateSet(m_ColorDescriptorPool, descriptors::DescriptorSetType::SET_LIGTHING_PASS);

		VkDescriptorImageInfo albedoInfo{ m_AlbedoAttachment->Sampler, m_AlbedoAttachment->View, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
		VkDescriptorImageInfo nrInfo{ m_NormalAttachment->Sampler, m_NormalAttachment->View, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
		VkDescriptorImageInfo aomeInfo{ m_MaterialAttachment->Sampler, m_MaterialAttachment->View, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
		VkDescriptorImageInfo depthInfo{ m_DepthAttachment->Sampler, m_DepthAttachment->View, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };

		std::vector<VkWriteDescriptorSet> writes =
		{
			dm.CreateImageWrite(m_ColorDescriptorSets[i], 0,
							  VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
							  &albedoInfo),
			dm.CreateImageWrite(m_ColorDescriptorSets[i], 1,
							  VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
							  &nrInfo),
			dm.CreateImageWrite(m_ColorDescriptorSets[i], 2,
							  VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
							  &aomeInfo),
			dm.CreateImageWrite(m_ColorDescriptorSets[i], 3,
							  VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
							  &depthInfo)
		};

		dm.UpdateSet(writes);
	}

	// Global Descriptor Set

	// Create descriptor pool
	std::vector<VkDescriptorPoolSize> poolSizes{
		{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, MAX_FRAMES_IN_FLIGHT},
		{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, MAX_FRAMES_IN_FLIGHT}
	};

	m_GlobalDescriptorPool = dm.CreatePool(poolSizes, MAX_FRAMES_IN_FLIGHT);

	for (int idx{}; idx < MAX_FRAMES_IN_FLIGHT; ++idx)
	{
		m_GlobalDescriptorSets[idx] = dm.AllocateSet(m_GlobalDescriptorPool, descriptors::DescriptorSetType::SET_GLOBAL);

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
			dm.CreateBufferWrite(m_GlobalDescriptorSets[idx], 0,
							  VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
							  &cameraUBO),
			dm.CreateBufferWrite(m_GlobalDescriptorSets[idx], 1,
							  VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
							  &lightSSBO)
		};

		dm.UpdateSet(writes);
	}
}

void vkr::LightingPass::Bind(VkCommandBuffer cmd, uint32_t frameIndex)
{
	// Bind descriptor set
	vkCmdBindDescriptorSets(
		cmd,
		VK_PIPELINE_BIND_POINT_GRAPHICS,
		m_Pipeline->GetPipelineLayout(),
		2,
		1, &m_ColorDescriptorSets[frameIndex],
		0, nullptr
	);

	vkCmdBindDescriptorSets(
		cmd,
		VK_PIPELINE_BIND_POINT_GRAPHICS,
		m_Pipeline->GetPipelineLayout(),
		0,
		1, &m_GlobalDescriptorSets[frameIndex],
		0, nullptr
	);
}