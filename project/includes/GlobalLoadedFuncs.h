#pragma once

#ifndef VK_USE_PLATFORM_WIN32_KHR
#define VK_USE_PLATFORM_WIN32_KHR
#endif

#ifndef GLFW_INCLUDE_VULKAN
#define GLFW_INCLUDE_VULKAN
#endif

#include <GLFW/glfw3.h>
#include <stdexcept>

// Use Vulkan's typedef exactly
extern PFN_vkCmdSetVertexInputEXT vkCmdSetVertexInput;

void LoadVulkanFunctions(VkDevice device);