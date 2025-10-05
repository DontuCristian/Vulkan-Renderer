#include "DescriptorManager.h"

void vkr::descriptors::DescriptorManager::Init(Context::VulkanContext* context) 
{
    m_Context = context;
}

void vkr::descriptors::DescriptorManager::Cleanup() 
{
    // Destroy all descriptor set layouts
    for (auto& layout : m_SetLayouts) {
        if (layout) {
            vkDestroyDescriptorSetLayout(m_Context->GetDevice(), layout, nullptr);
            layout = VK_NULL_HANDLE;
        }
    }
}

VkDescriptorSetLayout vkr::descriptors::DescriptorManager::CreateSetLayout(DescriptorSetType setType,const std::vector<VkDescriptorSetLayoutBinding>& bindings)
{
    // Return existing layout if already created
    if (m_SetLayouts[setType]) {
        return m_SetLayouts[setType];
    }

    VkDescriptorSetLayoutCreateInfo layoutInfo{};
    layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutInfo.bindingCount = static_cast<uint32_t>(bindings.size());
    layoutInfo.pBindings = bindings.data();

    VkDescriptorSetLayout layout;
    if (vkCreateDescriptorSetLayout(m_Context->GetDevice(), &layoutInfo, nullptr, &layout) != VK_SUCCESS)
    {
		throw std::runtime_error("Failed to create descriptor set layout!");
    }

    m_SetLayouts[setType] = layout;
    return layout;
}

VkDescriptorPool vkr::descriptors::DescriptorManager::CreatePool(const std::vector<VkDescriptorPoolSize>& poolSizes,uint32_t maxSets)
{
    VkDescriptorPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.poolSizeCount = static_cast<uint32_t>(poolSizes.size());
    poolInfo.pPoolSizes = poolSizes.data();
    poolInfo.maxSets = maxSets;
    poolInfo.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;

    VkDescriptorPool pool;
    if (vkCreateDescriptorPool(m_Context->GetDevice(), &poolInfo, nullptr, &pool) != VK_SUCCESS)
    {
		throw std::runtime_error("Failed to create descriptor pool!");
    }

    return pool;
}

VkDescriptorSet vkr::descriptors::DescriptorManager::AllocateSet(VkDescriptorPool pool,DescriptorSetType setType)
{
    VkDescriptorSetAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocInfo.descriptorPool = pool;
    allocInfo.descriptorSetCount = 1;
    allocInfo.pSetLayouts = &m_SetLayouts[setType];

    VkDescriptorSet descriptorSet;
    if (vkAllocateDescriptorSets(m_Context->GetDevice(), &allocInfo, &descriptorSet) != VK_SUCCESS)
    {
		throw std::runtime_error("Failed to allocate descriptor set!");
    }

    return descriptorSet;
}

std::vector<VkDescriptorSet> vkr::descriptors::DescriptorManager::AllocateSets(VkDescriptorPool pool,DescriptorSetType setType,uint32_t count)
{
    std::vector<VkDescriptorSetLayout> layouts(count, m_SetLayouts[setType]);

    VkDescriptorSetAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocInfo.descriptorPool = pool;
    allocInfo.descriptorSetCount = count;
    allocInfo.pSetLayouts = layouts.data();

    std::vector<VkDescriptorSet> sets(count);
    if (vkAllocateDescriptorSets(m_Context->GetDevice(), &allocInfo, sets.data()) != VK_SUCCESS)
    {
		throw std::runtime_error("Failed to allocate descriptor sets!");
    }

    return sets;
}

VkWriteDescriptorSet vkr::descriptors::DescriptorManager::CreateBufferWrite(
    VkDescriptorSet set,
    uint32_t binding,
    VkDescriptorType type,
    const VkDescriptorBufferInfo* bufferInfo
) {
    VkWriteDescriptorSet write{};
    write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write.dstSet = set;
    write.dstBinding = binding;
    write.descriptorType = type;
    write.descriptorCount = 1;
    write.pBufferInfo = bufferInfo;
    return write;
}

VkWriteDescriptorSet vkr::descriptors::DescriptorManager::CreateImageWrite(VkDescriptorSet set,uint32_t binding,VkDescriptorType type,const VkDescriptorImageInfo* imageInfo) 
{
    VkWriteDescriptorSet write{};
    write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write.dstSet = set;
    write.dstBinding = binding;
    write.descriptorType = type;
    write.descriptorCount = 1;
    write.pImageInfo = imageInfo;
    return write;
}

void vkr::descriptors::DescriptorManager::UpdateSet(const std::vector<VkWriteDescriptorSet>& writes) 
{
    vkUpdateDescriptorSets(
        m_Context->GetDevice(),
        static_cast<uint32_t>(writes.size()),
        writes.data(),
        0, nullptr
    );
}

VkDescriptorSetLayout vkr::descriptors::DescriptorManager::GetSetLayout(DescriptorSetType setType) const
{
    return m_SetLayouts[setType];
}

std::vector<VkDescriptorSetLayout> vkr::descriptors::DescriptorManager::GetPipelineLayouts() const
{
    std::vector<VkDescriptorSetLayout> layouts;
    for (auto layout : m_SetLayouts) {
        if (layout) layouts.push_back(layout);
    }
    return layouts;
}