#include "GlobalLoadedFuncs.h"

PFN_vkCmdSetVertexInputEXT vkCmdSetVertexInput = nullptr;

void LoadVulkanFunctions(VkDevice device)
{
    vkCmdSetVertexInput = reinterpret_cast<PFN_vkCmdSetVertexInputEXT>(
        vkGetDeviceProcAddr(device, "vkCmdSetVertexInputEXT"));

    if (!vkCmdSetVertexInput) {
        throw std::runtime_error("Failed to load vkCmdSetVertexInputEXT");
    }
}