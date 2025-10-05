#include "GBufferPass.h"
#include "Renderer.h"
#include "DescriptorManager.h"
#include "Light.h"

void vkr::GBufferPass::Init(Context::VulkanContext* context, Renderer* renderer, Pipeline* pipeline, std::vector<ColorAttachment*>& attachments)
{
	m_Context = context;
	m_Renderer = renderer;
	m_Pipeline = pipeline;
	// Initialize GBuffer attachments
	m_AlbedoAttachment = attachments[0];
	m_NormalAttachment = attachments[1];
	m_MaterialAttachment = attachments[2];
	m_DepthAttachment = attachments[3];

	CreateDescriptorSets();
}

void vkr::GBufferPass::Cleanup()
{
	if (m_DescriptorPool != VK_NULL_HANDLE)
	{
		vkDestroyDescriptorPool(m_Context->GetDevice(), m_DescriptorPool, nullptr);
	}
}

void vkr::GBufferPass::BeginPass(VkCommandBuffer cmd, uint32_t frameIdx)
{

	m_Pipeline->Bind(cmd);

	VkRenderingAttachmentInfo colorAttachment{};
	colorAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
	colorAttachment.imageView = m_AlbedoAttachment->View;
	colorAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
	colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	colorAttachment.clearValue.color = { {0.0f, 0.0f, 0.0f, 1.0f} };

	VkRenderingAttachmentInfo normalAttachment{};
	normalAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
	normalAttachment.imageView = m_NormalAttachment->View;
	normalAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
	normalAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	normalAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	normalAttachment.clearValue.color = { {0.0f, 0.0f, 0.0f, 1.0f} };

	VkRenderingAttachmentInfo materialAttachment{};
	materialAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
	materialAttachment.imageView = m_MaterialAttachment->View;
	materialAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
	materialAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	materialAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	materialAttachment.clearValue.color = { {0.0f, 0.0f, 0.0f, 1.0f} };

	VkRenderingAttachmentInfo depthAttachment{};
	depthAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
	depthAttachment.imageView = m_DepthAttachment->View;
	depthAttachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
	depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD; // Load depth from prepass
	depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;

	VkRenderingAttachmentInfo colorAttachments[] = { colorAttachment, normalAttachment, materialAttachment };

	VkRenderingInfo gbufferPass{};
	gbufferPass.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
	gbufferPass.renderArea.offset = { 0, 0 };
	gbufferPass.renderArea.extent = m_Renderer->GetSwapchainExtent();
	gbufferPass.layerCount = 1;
	gbufferPass.colorAttachmentCount = 3;
	gbufferPass.pColorAttachments = colorAttachments;
	gbufferPass.pDepthAttachment = &depthAttachment;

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

	vkCmdBeginRendering(cmd, &gbufferPass);

	vkCmdBindDescriptorSets(
		cmd,
		VK_PIPELINE_BIND_POINT_GRAPHICS,
		m_Pipeline->GetPipelineLayout(),
		0,
		1, &m_DescriptorSets[frameIdx],
		0, nullptr
	);
}

void vkr::GBufferPass::EndPass(VkCommandBuffer cmd)
{
	vkCmdEndRendering(cmd);


	for (auto& img : { m_AlbedoAttachment->Image, m_NormalAttachment->Image, m_MaterialAttachment->Image })
	{
		InsertMemoryBarrier(
			img,
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
			VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
			VK_IMAGE_ASPECT_COLOR_BIT,
			VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
			VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
			VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
			VK_ACCESS_SHADER_READ_BIT,
			cmd);
	}

	InsertMemoryBarrier(
		m_DepthAttachment->Image,
		VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
		VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
		VK_IMAGE_ASPECT_DEPTH_BIT,
		VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT,
		VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
		VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
		VK_ACCESS_SHADER_READ_BIT,
		cmd);
}

void vkr::GBufferPass::CreateDescriptorSets()
{
	auto& dm = descriptors::DescriptorManager::GetInstance();
	// Create descriptor pool
	std::vector<VkDescriptorPoolSize> poolSizes{ 
		{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, MAX_FRAMES_IN_FLIGHT},
		{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, MAX_FRAMES_IN_FLIGHT}
	};
	
	m_DescriptorPool = dm.CreatePool(poolSizes,MAX_FRAMES_IN_FLIGHT);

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