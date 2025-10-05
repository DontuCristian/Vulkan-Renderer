#include "Material.h"
#include "Light.h"

namespace vkr {

    Material::Material(VulkanData& vkdata, PBRMetadata& data)
        : m_Context(vkdata.Context), m_pPipeline(vkdata.Pipeline), m_PBRMetadata(data)
    {
        TextureCreateInfo textCreateInfo{
            vkdata.Context->GetAllocator(),
            vkdata.Renderer->GetCommandPool(),
            vkdata.Context->GetGraphicsQueue(),
            vkdata.Context->GetDevice(),
            vkdata.Context->GetPhysicalDevice()
		};

        m_NormalTexture = new Texture("textures/white.png",textCreateInfo, VK_FORMAT_R8G8B8A8_SRGB);
        m_EmissiveTexture = new Texture("textures/white.png", textCreateInfo, VK_FORMAT_R8G8B8A8_UNORM);
	    m_OcclusionTexture = new Texture("textures/white.png", textCreateInfo, VK_FORMAT_R8G8B8A8_SRGB);
        m_Renderer = vkdata.Renderer;
        CreateDescriptorSets();
    }

    Material::Material(VulkanData& vkdata, PBRMetadata& data, Texture* emissive, Texture* normal, Texture* occlusion) :
        m_Context(vkdata.Context), 
        m_pPipeline(vkdata.Pipeline), 
        m_PBRMetadata(data),
        m_NormalTexture(normal), 
        m_EmissiveTexture(emissive), 
        m_OcclusionTexture(occlusion)
    {
        TextureCreateInfo textCreateInfo{
            vkdata.Context->GetAllocator(),
            vkdata.Renderer->GetCommandPool(),
            vkdata.Context->GetGraphicsQueue(),
            vkdata.Context->GetDevice(),
            vkdata.Context->GetPhysicalDevice()
        };

        if(!m_NormalTexture)
            m_NormalTexture = new Texture("textures/white.png", textCreateInfo, VK_FORMAT_R8G8B8A8_UNORM);

        if (!m_EmissiveTexture)
            m_EmissiveTexture = new Texture("textures/white.png", textCreateInfo, VK_FORMAT_R8G8B8A8_SRGB);

        if (!m_OcclusionTexture)
            m_OcclusionTexture = new Texture("textures/white.png", textCreateInfo, VK_FORMAT_R8G8B8A8_SRGB);

        if (!data.MetallicRoughnessTexture)
            m_PBRMetadata.MetallicRoughnessTexture = new Texture("textures/white.png", textCreateInfo, VK_FORMAT_R8G8B8A8_SRGB);

        m_Renderer = vkdata.Renderer;
        CreateDescriptorSets();
	}

    Material::Material(Material&& other) noexcept: 
        m_Context(other.m_Context),
        m_pPipeline(other.m_pPipeline),
        m_Renderer(other.m_Renderer),
		m_PBRMetadata(std::move(other.m_PBRMetadata)),
        m_DescriptorSets(std::move(other.m_DescriptorSets)),
        m_DescriptorPool(other.m_DescriptorPool),
		m_NormalTexture(other.m_NormalTexture),
		m_EmissiveTexture(other.m_EmissiveTexture),
		m_OcclusionTexture(other.m_OcclusionTexture),
		m_EmissiveFactor(other.m_EmissiveFactor),
        m_AlphaBlending(other.m_AlphaBlending),
        m_DoubleSided(other.m_DoubleSided)
    {
        other.m_Context = nullptr;
        other.m_pPipeline = nullptr;
        other.m_Renderer = nullptr;
        other.m_DescriptorPool = VK_NULL_HANDLE;
		other.m_NormalTexture = nullptr;
		other.m_EmissiveTexture = nullptr;
		other.m_OcclusionTexture = nullptr;
        other.m_EmissiveFactor = glm::vec3(0.0f);
        other.m_AlphaBlending = false;
		other.m_DoubleSided = false;
    }

    Material& Material::operator=(Material&& other) noexcept
    {
        if (this != &other)
        {
            m_Context = other.m_Context;
            m_pPipeline = other.m_pPipeline;
            m_Renderer = other.m_Renderer;
			m_PBRMetadata = std::move(other.m_PBRMetadata);
            m_DescriptorSets = std::move(other.m_DescriptorSets);
            m_DescriptorPool = other.m_DescriptorPool;
			m_NormalTexture = other.m_NormalTexture;
			m_EmissiveTexture = other.m_EmissiveTexture;
			m_OcclusionTexture = other.m_OcclusionTexture;
			m_EmissiveFactor = other.m_EmissiveFactor;
			m_AlphaBlending = other.m_AlphaBlending;
			m_DoubleSided = other.m_DoubleSided;

            other.m_Context = nullptr;
            other.m_pPipeline = nullptr;
            other.m_Renderer = nullptr;
			other.m_PBRMetadata = PBRMetadata{};
			other.m_DescriptorSets.fill(VK_NULL_HANDLE);
            other.m_DescriptorPool = VK_NULL_HANDLE;
			other.m_NormalTexture = nullptr;
			other.m_EmissiveTexture = nullptr;
			other.m_OcclusionTexture = nullptr;
			other.m_EmissiveFactor = glm::vec3(0.0f);
			other.m_AlphaBlending = false;
			other.m_DoubleSided = false;
        }
        return *this;
    }
    

    Material::~Material() 
    {
        if (m_Context && m_Context->GetDevice() != VK_NULL_HANDLE)
        {
            if (m_DescriptorPool != VK_NULL_HANDLE)
            {
                vkDestroyDescriptorPool(m_Context->GetDevice(), m_DescriptorPool, nullptr);
            }
        }
    }    

    void Material::CreateDescriptorSets() 
    {
		auto& dm = descriptors::DescriptorManager::GetInstance();

        std::vector<VkDescriptorPoolSize> matPoolSizes{ {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER , 3 * MAX_FRAMES_IN_FLIGHT} };

		// Create descriptor pool
        m_DescriptorPool = dm.CreatePool(matPoolSizes,MAX_FRAMES_IN_FLIGHT);

        for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) 
        {
            m_DescriptorSets[i] = dm.AllocateSet(m_DescriptorPool, descriptors::DescriptorSetType::SET_MATERIAL);

            // Binding 1: Base color texture
            VkDescriptorImageInfo baseColorInfo{};
            baseColorInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            baseColorInfo.imageView = m_PBRMetadata.BaseColorTexture->GetImageView();
            baseColorInfo.sampler = m_PBRMetadata.BaseColorTexture->GetSampler();

            // Binding 2: Normal map
            VkDescriptorImageInfo normalMapInfo{};
            normalMapInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            normalMapInfo.imageView = m_NormalTexture->GetImageView();
            normalMapInfo.sampler = m_NormalTexture->GetSampler();

            // Binding 3: MetallicRoughness texture
            VkDescriptorImageInfo mrTextureInfo{};
            mrTextureInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            mrTextureInfo.imageView = m_PBRMetadata.MetallicRoughnessTexture->GetImageView();
            mrTextureInfo.sampler = m_PBRMetadata.MetallicRoughnessTexture->GetSampler();

            std::vector<VkWriteDescriptorSet> writes = 
            {
                dm.CreateImageWrite(m_DescriptorSets[i], 0,
                                  VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                                  &baseColorInfo),
                dm.CreateImageWrite(m_DescriptorSets[i], 1,
                                  VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                                  &normalMapInfo),
                dm.CreateImageWrite(m_DescriptorSets[i], 2,
                                  VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                                  &mrTextureInfo)
            };

            dm.UpdateSet(writes);
        }
    }


    void Material::Bind(VkCommandBuffer commandBuffer, uint32_t currentFrame) 
    {
        vkCmdBindDescriptorSets(
            commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            m_pPipeline->GetPipelineLayout(),
            1,
            1,
            &m_DescriptorSets[currentFrame],
            0,
            nullptr
        );
    }

    void Material::PushConstantsCommand(VkCommandBuffer& commandBuffer)
    {
		MatPushConstants matPushConstants{};
		matPushConstants.BaseColorFactor = m_PBRMetadata.BaseColorFactor;
		matPushConstants.MetallicFactor = m_PBRMetadata.MetallicFactor;
		matPushConstants.RoughnessFactor = m_PBRMetadata.RoughnessFactor;
        
        vkCmdPushConstants(
            commandBuffer,
            m_pPipeline->GetPipelineLayout(),
            VK_SHADER_STAGE_FRAGMENT_BIT,
            sizeof(glm::mat4),
            sizeof(MatPushConstants),
            &matPushConstants
		);
	}

}