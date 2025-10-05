#pragma once

#ifndef VK_USE_PLATFORM_WIN32_KHR
	#define VK_USE_PLATFORM_WIN32_KHR
#endif

#ifndef GLFW_INCLUDE_VULKAN
	#define GLFW_INCLUDE_VULKAN
#endif

#include <GLFW/glfw3.h>
#include <stdexcept>
#include <vector>
#include <array>
#include <unordered_map>

#include "Singleton.h"
#include "VulkanContext.h"

namespace vkr::descriptors 
{
    enum DescriptorSetType {
        SET_GLOBAL = 0,      // Frame-level data (camera, lights)
        SET_MATERIAL = 1,    // Material textures/parameters
        SET_LIGTHING_PASS = 2,        // Ligthing pass data (e.g albedo, normal)
        SET_BLIT_PASS = 3,      // HDR texture
        MAX_SET_TYPES = 4    // Keep this updated if adding more sets
    };

    class DescriptorManager : public vkr::Singleton<DescriptorManager> 
    {
    public:
        DescriptorManager() = default;
        ~DescriptorManager() = default;

        // Initialize with Vulkan device
        void Init(Context::VulkanContext* context );

        // Cleanup all resources
        void Cleanup();

        // Create or retrieve a descriptor set layout for a specific set type
        VkDescriptorSetLayout CreateSetLayout(DescriptorSetType setType,const std::vector<VkDescriptorSetLayoutBinding>& bindings);

        // Create a descriptor pool with specific configuration
        VkDescriptorPool CreatePool(const std::vector<VkDescriptorPoolSize>& poolSizes,uint32_t maxSets);

        // Allocate a descriptor set from a pool
        VkDescriptorSet AllocateSet(VkDescriptorPool pool,DescriptorSetType setType);

        // Allocate multiple descriptor sets (e.g., for frame-in-flight)
        std::vector<VkDescriptorSet> AllocateSets(VkDescriptorPool pool,DescriptorSetType setType, uint32_t count);

        // Helper to create buffer descriptor writes
        VkWriteDescriptorSet CreateBufferWrite(VkDescriptorSet set,uint32_t binding,VkDescriptorType type,const VkDescriptorBufferInfo* bufferInfo);

        // Helper to create image descriptor writes
        VkWriteDescriptorSet CreateImageWrite(VkDescriptorSet set,uint32_t binding,VkDescriptorType type,const VkDescriptorImageInfo* imageInfo);

        // Update descriptor sets with provided writes
        void UpdateSet(const std::vector<VkWriteDescriptorSet>& writes);

        // Get layout for pipeline creation
        VkDescriptorSetLayout GetSetLayout(DescriptorSetType setType) const;

        // Get all layouts in set index order
        std::vector<VkDescriptorSetLayout> GetPipelineLayouts() const;

    private:

        Context::VulkanContext* m_Context{};
        std::array<VkDescriptorSetLayout, MAX_SET_TYPES> m_SetLayouts = {};
    };
}