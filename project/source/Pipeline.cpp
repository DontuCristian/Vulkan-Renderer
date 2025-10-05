#pragma once
#include "Pipeline.h"
#include <iostream>
#include <Mesh.h>
#include <VulkanContext.h>
#include <Renderer.h>
#include "Material.h"
#include "Camera.h"

vkr::Pipeline::Pipeline(Context::VulkanContext* context, Renderer* renderer, const std::string& vertPath, const std::string& fragPath, PipelineType type)
{
	m_Context = context;
	m_Type = type;


	// Determine which descriptor sets this pipeline uses
	switch (m_Type) {
	case PipelineType::DepthPrepass:
		m_UsedSets = { descriptors::DescriptorSetType::SET_GLOBAL };
		break;

	case PipelineType::GPass:
		m_UsedSets = { descriptors::DescriptorSetType::SET_GLOBAL, descriptors::DescriptorSetType::SET_MATERIAL };
		break;

	case PipelineType::Fullpass:
		m_UsedSets = { descriptors::DescriptorSetType::SET_GLOBAL, descriptors::DescriptorSetType::SET_LIGTHING_PASS };
		break;

	case PipelineType::BlitPass:
		descriptors::DescriptorSetType		m_UsedSets = { descriptors::DescriptorSetType::SET_BLIT_PASS };
		break;
	}

	CreatePipelineLayout();
	CreateGraphicsPipeline(renderer, vertPath, fragPath);

}

vkr::Pipeline::~Pipeline()
{
	vkDestroyPipeline(m_Context->GetDevice(), m_GraphicsPipeline, nullptr);
	vkDestroyPipelineLayout(m_Context->GetDevice(), m_PipelineLayout, nullptr);
}

void vkr::Pipeline::Bind(VkCommandBuffer& commandBuffer)
{
	vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_GraphicsPipeline);
}

void vkr::Pipeline::CreatePipelineLayout() 
{
	auto& dm = descriptors::DescriptorManager::GetInstance();
	std::vector<VkDescriptorSetLayout> layouts{};
	layouts.push_back(dm.GetSetLayout(descriptors::DescriptorSetType::SET_GLOBAL));
	layouts.push_back(dm.GetSetLayout(descriptors::DescriptorSetType::SET_MATERIAL));
	layouts.push_back(dm.GetSetLayout(descriptors::DescriptorSetType::SET_LIGTHING_PASS));
	layouts.push_back(dm.GetSetLayout(descriptors::DescriptorSetType::SET_BLIT_PASS));

	VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
	pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
	pipelineLayoutInfo.setLayoutCount = static_cast<uint32_t>(layouts.size());
	pipelineLayoutInfo.pSetLayouts = layouts.data();


	// Push constants
	switch (m_Type)
	{
	case PipelineType::DepthPrepass:
	{
		// Both vertex and fragment stages
		VkPushConstantRange ranges[2]{};

		ranges[0].stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
		ranges[0].offset = 0;
		ranges[0].size = sizeof(glm::mat4);

		ranges[1].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
		ranges[1].offset = sizeof(glm::mat4);  // Must be after vertex data
		ranges[1].size = sizeof(MatPushConstants);

		pipelineLayoutInfo.pushConstantRangeCount = 2;
		pipelineLayoutInfo.pPushConstantRanges = ranges;
		break;
	}
	case PipelineType::GPass:
	{
		// Both vertex and fragment stages
		VkPushConstantRange ranges[2]{};

		ranges[0].stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
		ranges[0].offset = 0;
		ranges[0].size = sizeof(glm::mat4);

		ranges[1].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
		ranges[1].offset = sizeof(glm::mat4);  // Must be after vertex data
		ranges[1].size = sizeof(MatPushConstants);

		pipelineLayoutInfo.pushConstantRangeCount = 2;
		pipelineLayoutInfo.pPushConstantRanges = ranges;
		break;
	}
	case PipelineType::Fullpass:
	{
		pipelineLayoutInfo.pushConstantRangeCount = 0;
		pipelineLayoutInfo.pPushConstantRanges = nullptr;
		break;
	}
	case PipelineType::BlitPass:
	{
		// Fragment-only push constants
		VkPushConstantRange fragmentRange{};
		fragmentRange.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
		fragmentRange.offset = 0;
		fragmentRange.size = sizeof(CamConstant);

		pipelineLayoutInfo.pushConstantRangeCount = 1;
		pipelineLayoutInfo.pPushConstantRanges = &fragmentRange;
		break;
	}
	}

	if (vkCreatePipelineLayout(m_Context->GetDevice(), &pipelineLayoutInfo, nullptr, &m_PipelineLayout) != VK_SUCCESS)
	{
		throw std::runtime_error("Failed to create pipeline layout!");
	}
}


void vkr::Pipeline::CreateGraphicsPipeline(Renderer* renderer, const std::string& vertPath, const std::string& fragPath)
{
	auto vertShaderCode = ReadShaderFile(vertPath);
	auto fragShaderCode = ReadShaderFile(fragPath);

	std::cout << "Vert file size: " << std::to_string(sizeof(char) * vertShaderCode.size()) << std::endl;
	std::cout << "Frag file size: " << std::to_string(sizeof(char) * fragShaderCode.size()) << std::endl;

	VkShaderModule vertShader = CreateShaderModule(vertShaderCode);
	VkShaderModule fragShader = CreateShaderModule(fragShaderCode);

	VkPipelineShaderStageCreateInfo vertShaderStageInfo{};
	vertShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	vertShaderStageInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
	vertShaderStageInfo.module = vertShader;
	vertShaderStageInfo.pName = "main";

	VkPipelineShaderStageCreateInfo fragShaderStageInfo{};
	fragShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	fragShaderStageInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
	fragShaderStageInfo.module = fragShader;
	fragShaderStageInfo.pName = "main";
	

	std::vector<VkPipelineShaderStageCreateInfo> shaderStages { vertShaderStageInfo, fragShaderStageInfo };

	auto bindingDescription = vkr::Geometry::Vertex::GetBindingDescription();
	auto attributeDescriptions = vkr::Geometry::Vertex::GetAttributeDescriptions();

	VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
	inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
	inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
	inputAssembly.primitiveRestartEnable = VK_FALSE;

	VkPipelineViewportStateCreateInfo viewportState{};
	viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
	viewportState.viewportCount = 1;
	viewportState.scissorCount = 1;

	VkPipelineDepthStencilStateCreateInfo depthStencil{};
	depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
	depthStencil.depthTestEnable = (m_Type != PipelineType::Fullpass);
	depthStencil.depthWriteEnable = (m_Type == PipelineType::DepthPrepass);
	depthStencil.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
	depthStencil.depthBoundsTestEnable = VK_FALSE;
	depthStencil.minDepthBounds = 0.0f;
	depthStencil.maxDepthBounds = 1.0f;
	depthStencil.stencilTestEnable = VK_FALSE;
	depthStencil.front = {};
	depthStencil.back = {};


	VkPipelineRasterizationStateCreateInfo rasterizer{};
	rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
	rasterizer.depthClampEnable = VK_FALSE;
	rasterizer.rasterizerDiscardEnable = VK_FALSE;
	rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
	rasterizer.lineWidth = 1.0f;

	if (m_Type == PipelineType::GPass || m_Type == PipelineType::DepthPrepass)
	{
		rasterizer.cullMode = VK_CULL_MODE_BACK_BIT;	
	}
	else
	{
		rasterizer.cullMode = VK_CULL_MODE_NONE; // No culling in full pass
	}

	rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
	rasterizer.depthBiasEnable = VK_FALSE;
	rasterizer.depthBiasConstantFactor = 0.0f; // Optional
	rasterizer.depthBiasClamp = 0.0f; // Optional
	rasterizer.depthBiasSlopeFactor = 0.0f; // Optional

	VkPipelineMultisampleStateCreateInfo multisampling{};
	multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
	multisampling.sampleShadingEnable = VK_FALSE;
	multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
	multisampling.minSampleShading = 1.0f; // Optional
	multisampling.pSampleMask = nullptr; // Optional
	multisampling.alphaToCoverageEnable = VK_FALSE; // Optional
	multisampling.alphaToOneEnable = VK_FALSE; // Optional

	VkPipelineColorBlendAttachmentState blendAttachments[3] = {};
	uint32_t attachmentCount = 0;
	if (m_Type == PipelineType::GPass)
	{
		for (int i = 0; i < 3; i++) {
			blendAttachments[i].blendEnable = VK_FALSE; // no blending
			blendAttachments[i].colorWriteMask = VK_COLOR_COMPONENT_R_BIT |
				VK_COLOR_COMPONENT_G_BIT |
				VK_COLOR_COMPONENT_B_BIT |
				VK_COLOR_COMPONENT_A_BIT;

			attachmentCount++;
		}
	}
	else if (m_Type == PipelineType::Fullpass)
	{
		for (int i = 0; i < 3; i++) {
			blendAttachments[i].blendEnable = VK_FALSE; // no blending
			blendAttachments[i].colorWriteMask = VK_COLOR_COMPONENT_R_BIT |
				VK_COLOR_COMPONENT_G_BIT |
				VK_COLOR_COMPONENT_B_BIT |
				VK_COLOR_COMPONENT_A_BIT;
		}

		attachmentCount = 1;
	}
	else if (m_Type == PipelineType::BlitPass)
	{
		for (int i = 0; i < 3; i++) {
			blendAttachments[i].blendEnable = VK_FALSE; // no blending
			blendAttachments[i].colorWriteMask = VK_COLOR_COMPONENT_R_BIT |
				VK_COLOR_COMPONENT_G_BIT |
				VK_COLOR_COMPONENT_B_BIT |
				VK_COLOR_COMPONENT_A_BIT;
		}

		attachmentCount = 1;
	}
	else 
	{
		for (int i = 0; i < 3; i++) {
			blendAttachments[i].blendEnable = VK_FALSE; // no blending
			blendAttachments[i].colorWriteMask = 0;
		}
	}

	VkPipelineColorBlendStateCreateInfo colorBlending{};
	colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
	colorBlending.logicOpEnable = VK_FALSE;
	colorBlending.logicOp = VK_LOGIC_OP_COPY;
	colorBlending.attachmentCount = attachmentCount;
	colorBlending.pAttachments = blendAttachments;
	colorBlending.blendConstants[0] = 0.0f;
	colorBlending.blendConstants[1] = 0.0f;
	colorBlending.blendConstants[2] = 0.0f;
	colorBlending.blendConstants[3] = 0.0f;



	std::vector<VkDynamicState> dynamicStates = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR, VK_DYNAMIC_STATE_VERTEX_INPUT_EXT };

	VkPipelineDynamicStateCreateInfo dynamicState{};
	dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
	dynamicState.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size());
	dynamicState.pDynamicStates = dynamicStates.data();

	// Dynamic rendering info
	VkPipelineRenderingCreateInfo pipelineRenderingInfo{};
	pipelineRenderingInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;

	VkFormat colorFormats[3];
	
	if (m_Type == PipelineType::GPass)
	{
		
		colorFormats[0] = VK_FORMAT_R8G8B8A8_SRGB;   // Albedo
		colorFormats[1] = VK_FORMAT_R8G8B8A8_UNORM; // Normal + roughness
		colorFormats[2] = VK_FORMAT_R8G8B8A8_SRGB;  // Material (AO/Metal/Emissive)

		pipelineRenderingInfo.colorAttachmentCount = 3;
		pipelineRenderingInfo.pColorAttachmentFormats = colorFormats;
	}
	else if (m_Type == PipelineType::Fullpass)
	{
		colorFormats[0] = VK_FORMAT_R32G32B32A32_SFLOAT; // Final color output

		pipelineRenderingInfo.colorAttachmentCount = 1;
		pipelineRenderingInfo.pColorAttachmentFormats = colorFormats;
	}
	else if(m_Type == PipelineType::BlitPass)
	{
		colorFormats[0] = VK_FORMAT_R8G8B8A8_SRGB;
		pipelineRenderingInfo.colorAttachmentCount = 1;
		pipelineRenderingInfo.pColorAttachmentFormats = colorFormats;
	}
	else
	{
		pipelineRenderingInfo.colorAttachmentCount = 0;
		pipelineRenderingInfo.pColorAttachmentFormats = nullptr;
	}

	pipelineRenderingInfo.depthAttachmentFormat = renderer->FindDepthFormat();

	VkGraphicsPipelineCreateInfo pipelineInfo{};
	pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
	pipelineInfo.pNext = &pipelineRenderingInfo; // Use dynamic rendering info
	pipelineInfo.stageCount = static_cast<uint32_t>(shaderStages.size());
	pipelineInfo.pStages = shaderStages.data();
	pipelineInfo.pVertexInputState = nullptr;
	pipelineInfo.pInputAssemblyState = &inputAssembly;
	pipelineInfo.pViewportState = &viewportState;
	pipelineInfo.pRasterizationState = &rasterizer;
	pipelineInfo.pMultisampleState = &multisampling;
	pipelineInfo.pDepthStencilState = &depthStencil;
	pipelineInfo.pColorBlendState = &colorBlending;
	pipelineInfo.pDynamicState = &dynamicState;
	pipelineInfo.layout = m_PipelineLayout;
	pipelineInfo.renderPass = VK_NULL_HANDLE;
	pipelineInfo.subpass = 0;

	if (vkCreateGraphicsPipelines(m_Context->GetDevice(), VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &m_GraphicsPipeline) != VK_SUCCESS) 
	{
		throw std::runtime_error("Failed to create graphics pipeline!");
	}


	vkDestroyShaderModule(m_Context->GetDevice(), vertShader, nullptr);
	vkDestroyShaderModule(m_Context->GetDevice(), fragShader, nullptr);
}

VkShaderModule vkr::Pipeline::CreateShaderModule(const std::vector<char>& code) const
{

	VkShaderModuleCreateInfo createInfo{};
	createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
	createInfo.codeSize = code.size();
	createInfo.pCode = reinterpret_cast<const uint32_t*>(code.data());

	VkShaderModule shaderModule;

	VkResult result = vkCreateShaderModule(m_Context->GetDevice(), &createInfo, nullptr, &shaderModule);

	if (result != VK_SUCCESS)
	{
		throw std::runtime_error("Failed to create shader module!!!");
	}

	return shaderModule;

}

std::vector<char> vkr::Pipeline::ReadShaderFile(const std::string& filename) 
{
	if (filename.empty())
		return std::vector<char>(0);

	std::ifstream file(filename, std::ios::ate | std::ios::binary);

	if (!file.is_open()) {
		throw std::runtime_error("Failed to open file!");
	}

	size_t fileSize = (size_t)file.tellg();
	std::vector<char> buffer(fileSize);

	file.seekg(0);
	file.read(buffer.data(), fileSize);

	file.close();

	return buffer;
}
