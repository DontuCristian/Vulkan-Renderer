#include "BlitPass.h"
#include "Helpers.h"
#include "Renderer.h"

void vkr::BlitPass::Init(Context::VulkanContext* context, Renderer* renderer, Pipeline* pipeline, ColorAttachment* attachment)
{
    m_Context = context;
    m_Pipeline = pipeline;
	m_Renderer = renderer;
    m_DescriptorSets.resize(MAX_FRAMES_IN_FLIGHT);

	m_BlitAttachment = attachment;

    // Create descriptor sets for the blit pass
    CreateDescriptorSets();
}

void vkr::BlitPass::Cleanup()
{
	if (m_DescriptorPool != VK_NULL_HANDLE)
	{
		vkDestroyDescriptorPool(m_Context->GetDevice(), m_DescriptorPool, nullptr);
	}
}

void vkr::BlitPass::Render(VkCommandBuffer cmd, uint32_t frameIdx ,const CamConstant& cam)
{

	InsertMemoryBarrier(
		m_BlitAttachment->Image,
		VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
		VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
		VK_IMAGE_ASPECT_COLOR_BIT,
		VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
		VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
		VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
		VK_ACCESS_SHADER_READ_BIT,
		cmd);

	BeginPass(cmd);

	vkr::CamConstant camConst{};
	camConst.Aperture = cam.Aperture;
	camConst.ShutterSpeed = cam.ShutterSpeed;
	camConst.ISO = cam.ISO;

	vkCmdPushConstants(
		cmd,
		m_Pipeline->GetPipelineLayout(),
		VK_SHADER_STAGE_FRAGMENT_BIT,
		0,
		sizeof(vkr::CamConstant),
		&cam);

	Bind(cmd, frameIdx);

	// Fullscreen triangle draw
	vkCmdDraw(cmd, 3, 1, 0, 0);

	vkCmdEndRendering(cmd);
}

void vkr::BlitPass::BeginPass(VkCommandBuffer cmd)
{
	m_Pipeline->Bind(cmd);

	VkRenderingAttachmentInfo colorAttachment{};
	colorAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
	colorAttachment.imageView = m_Renderer->GetSwapchainImageView();
	colorAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
	colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	colorAttachment.clearValue.color = { {0.3f, 0.3f, 0.3f, 1.0f} };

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

void vkr::BlitPass::UpdatePushConstants(VkCommandBuffer cmd, const CamConstant& cam)
{
    vkCmdPushConstants(cmd, 
        m_Pipeline->GetPipelineLayout(), 
        VK_SHADER_STAGE_FRAGMENT_BIT, 
        0, sizeof(CamConstant), 
        &cam);
}

void vkr::BlitPass::Bind(VkCommandBuffer cmd, uint32_t frameIndex)
{
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline->GetPipelineLayout(), 3, 1, &m_DescriptorSets[frameIndex], 0, nullptr);
}

void vkr::BlitPass::CreateDescriptorSets() 
{
    auto& dm = vkr::descriptors::DescriptorManager::GetInstance();

	std::vector<VkDescriptorPoolSize> blitPoolSizes{ {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, MAX_FRAMES_IN_FLIGHT} };

	m_DescriptorPool = dm.CreatePool(blitPoolSizes,MAX_FRAMES_IN_FLIGHT);

    // Set 2: Blit pass resources
    for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) 
	{
        m_DescriptorSets[i] = dm.AllocateSet(m_DescriptorPool, descriptors::DescriptorSetType::SET_BLIT_PASS);

        VkDescriptorImageInfo imageInfo{
			.sampler = m_BlitAttachment->Sampler,
            .imageView = m_BlitAttachment->View,
            .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
        };

        std::vector<VkWriteDescriptorSet> writes = {
            dm.CreateImageWrite(m_DescriptorSets[i], 0,
                              VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                              &imageInfo)
        };

        dm.UpdateSet(writes);
    }
}
