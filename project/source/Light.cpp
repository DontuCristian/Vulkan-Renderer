#include "Light.h"
#include "DescriptorManager.h"

namespace vkr {

    void LightManager::Init(Context::VulkanContext* context)
    {
		m_Allocator = context->GetAllocator();

        // Initialize light data
        m_Lights.reserve(MAX_LIGHTS);

        // Create SSBO for lights
		CreateSSBO();
    }

    LightManager::~LightManager()
    {
        vmaDestroyBuffer(m_Allocator, m_LightSSBO, m_Allocation);
    }
	void vkr::LightManager::CreateSSBO()
    {
        // Buffer creation info
        VkBufferCreateInfo bufferInfo = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
        bufferInfo.size = sizeof(LightData) * MAX_LIGHTS;
        bufferInfo.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
        bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        // VMA allocation info
        VmaAllocationCreateInfo allocInfo = {};
        allocInfo.usage = VMA_MEMORY_USAGE_AUTO;
        allocInfo.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
            VMA_ALLOCATION_CREATE_MAPPED_BIT;
        allocInfo.requiredFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
            VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

        // Create buffer
        VmaAllocationInfo allocInfoResult;
        vmaCreateBuffer(m_Allocator, &bufferInfo, &allocInfo, &m_LightSSBO, &m_Allocation, &allocInfoResult);

        // Initialize with disabled lights
        LightData* initData = (LightData*)allocInfoResult.pMappedData;
        for (uint32_t i = 0; i < MAX_LIGHTS; i++) {
            initData[i].position.w = -1.0f; // Disabled flag
        }
    }

    void vkr::LightManager::Update(VkCommandBuffer commandBuffer, uint32_t currentFrame)
    {
        // Map memory and update lights
        LightData* data;
        vmaMapMemory(m_Allocator, m_Allocation, (void**)&data);

        // Copy active lights
        for (size_t i = 0; i < m_NrOfLights; i++) 
        {
            data[i] = m_Lights[i];
        }

        // Disable unused slots
        for (size_t i = m_NrOfLights; i < MAX_LIGHTS; i++) 
        {
            data[i].position.w = -1.0f; // Disable flag
        }

        vmaUnmapMemory(m_Allocator, m_Allocation);
    }
}