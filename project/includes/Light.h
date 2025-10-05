#pragma once
#include "VulkanContext.h"
#include "Pipeline.h"
#include "Renderer.h"
#include "Singleton.h"

namespace vkr {

    static constexpr uint32_t MAX_LIGHTS = 64;

    struct LightData {
        alignas(16) glm::vec4 position;       // w: type (0=dir, 1=point)
        alignas(16) glm::vec4 colorIntensity;  // rgb: color, a: intensity
		alignas(16) glm::vec4 params;          // x: range, y: ligthCount, w: type (0=dir, 1=point, -1=unused)
    };

    class LightManager : public Singleton<LightManager>
    {
    public:
        LightManager() = default;
        ~LightManager();

		void Init(Context::VulkanContext* context);

        void AddDirectionalLight(const glm::vec3& direction, const glm::vec3& color, float intensity) 
        {
			m_NrOfLights++;

            LightData light{};
            light.position = glm::vec4(glm::normalize(direction), 0.0f); // w=0
            light.colorIntensity = glm::vec4(color, intensity);
            m_Lights.push_back(light);

            m_Lights[0].params.y = m_NrOfLights; // Update total light count in first light
        }

        void AddPointLight(const glm::vec3& position, const glm::vec3& color, float intensity, float range = 0.0f) 
        {
            m_NrOfLights++;

            LightData light{};
            light.position = glm::vec4(position, 1.0f); // w=1
            light.colorIntensity = glm::vec4(color, intensity);
            light.params.x = range;
            m_Lights.push_back(light);

			m_Lights[0].params.y = m_NrOfLights; // Update total light count in first light
        }

        void Update(VkCommandBuffer commandBuffer, uint32_t currentFrame);

		VkBuffer GetLightSSBO() const { return m_LightSSBO; }

    private:

        std::array<VkDescriptorSet, MAX_FRAMES_IN_FLIGHT> m_DescriptorSets{};

        VkDescriptorPool m_DescriptorPool{};
        std::vector<LightData> m_Lights;

        VmaAllocator m_Allocator;
        VkBuffer m_LightSSBO;
        VmaAllocation m_Allocation;

        uint32_t m_NrOfLights{};

        void CreateSSBO();
    };

}