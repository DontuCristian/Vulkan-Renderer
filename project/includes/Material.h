	#pragma once

	#include "VulkanContext.h"
	#include "Pipeline.h"
	#include "Texture.h"
	#include "Renderer.h"

	namespace vkr {

		class Renderer;

		struct MatPushConstants
		{
			glm::vec4 BaseColorFactor{ 1.0f };
			float MetallicFactor{ 1.0f };
			float RoughnessFactor{ 1.0f };
		};

		struct PBRMetadata 
		{
			glm::vec4 BaseColorFactor { 1.0f };
			Texture* BaseColorTexture{ nullptr };

			float MetallicFactor { 1.0f };
			float RoughnessFactor { 1.0f };
			Texture* MetallicRoughnessTexture { nullptr };
		};

		struct VulkanData
		{
			Context::VulkanContext* Context;
			Renderer* Renderer;
			Pipeline* Pipeline;
		};

		class Material {
		public:
			Material(VulkanData& vkdata, PBRMetadata& data);
			Material(VulkanData&, PBRMetadata& data, Texture* emissive, Texture* normal, Texture* occlusion);
			~Material();

			Material(const Material&) = delete;
			Material& operator=(const Material&) = delete;

			Material(Material&&) noexcept;
			Material& operator=(Material&&) noexcept;

			void Bind(VkCommandBuffer commandBuffer, uint32_t currentFrame);
			void PushConstantsCommand(VkCommandBuffer& commandBuffer);

			Pipeline* GetPipeline() const { return m_pPipeline; }

			void SetEmissiveFactor(const glm::vec3& factor) { m_EmissiveFactor = factor; }
			void SetAlphaBlending(bool enabled) { m_AlphaBlending = enabled; }
			void SetDoubleSided(bool enabled) { m_DoubleSided = enabled; }

		private:
			Context::VulkanContext* m_Context;
			Pipeline* m_pPipeline;
			Renderer* m_Renderer;

			std::array<VkDescriptorSet, MAX_FRAMES_IN_FLIGHT> m_DescriptorSets{};
			VkDescriptorPool m_DescriptorPool{};

			PBRMetadata m_PBRMetadata;

			Texture* m_NormalTexture;
			Texture* m_EmissiveTexture;
			Texture* m_OcclusionTexture;

			glm::vec3 m_EmissiveFactor{ 0.0f };

			bool m_AlphaBlending{ false };
			bool m_DoubleSided{ false };

			void CreateDescriptorSets();
		};

	}