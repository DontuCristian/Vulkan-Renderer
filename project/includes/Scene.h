#pragma once
#include <string>
#include <vector>

namespace vkr
{

	class Scene
	{
	public:
		Scene() = default;
		~Scene() = default;
		void Update(float deltaTime);

		void Render();
	private:

	};

}