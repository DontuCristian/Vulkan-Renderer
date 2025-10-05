#pragma once
#include "Mesh.h"
#include "Material.h"

#include <glm/glm.hpp>
#include <memory>

namespace vkr {

    class Mesh;
    class Material;

    struct RenderObject 
	{
		RenderObject() = default;
		~RenderObject() = default;

        RenderObject(const RenderObject& other) noexcept;
        RenderObject& operator=(const RenderObject& other) noexcept;

        RenderObject(RenderObject&& other) noexcept;
        RenderObject& operator=(RenderObject&& other) noexcept;

		void Update(float dt);
        void Render(VkCommandBuffer commandBuffer, uint32_t currentFrame, PipelineType type) const;

		void Rotate(float angle, const glm::vec3& axis);
		void Translate(const glm::vec3& translation);
		void Scale(const glm::vec3& scale);

		glm::mat4 m_ModelMatrix{};
        Geometry::Mesh* m_pMesh{};
    };

}

