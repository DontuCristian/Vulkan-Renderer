#pragma once
#include "Command.h"
#include "Singleton.h"
#include <GLFW/glfw3.h>

#include <string>
#include <unordered_map>
#include <memory>


namespace vkr::input
{
	struct CmdBinding
	{
		int Key{};
		int Action{};
		std::unique_ptr<vkr::Command> Command{};
	};

	struct MouseInput
	{
		double LastX{};
		double LastY{};
		bool FirstMouseMove{ true };
	};

	class InputManager final: public vkr::Singleton<InputManager>
	{
	public:
		InputManager() = default;
		~InputManager() = default;
		void ProcessInput(GLFWwindow* window);

		void Init(GLFWwindow* window);
		void BindCommand(const std::string& name,int action, int key, std::unique_ptr<vkr::Command> command);
		void RemoveCommand(const std::string& name);

		void AddMouseCommand(std::unique_ptr<vkr::MouseCommand> command)
		{
			m_MouseCommands.push_back(std::move(command));
		}

	private:
		void CursorPositionCallback(GLFWwindow* window, double xpos, double ypos);

		void ToggleCursor(GLFWwindow* window, bool enable);

		std::unordered_map<std::string, CmdBinding> m_CommandBindings;
		std::vector<std::unique_ptr<vkr::MouseCommand>> m_MouseCommands;

		MouseInput m_MouseInput{};
	};
}