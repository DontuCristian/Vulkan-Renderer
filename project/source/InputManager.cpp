#include "InputManager.h"
#include <iostream>

void vkr::input::InputManager::ProcessInput(GLFWwindow* window)
{
    glfwPollEvents();
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
    {
        glfwSetWindowShouldClose(window, true);
    }

    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_1) == GLFW_PRESS)
		ToggleCursor(window, false);
    else if(glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_2) == GLFW_PRESS)
		ToggleCursor(window, true);

    for (auto& element : m_CommandBindings)
    {
        auto& binding = element.second;

        if (glfwGetKey(window, binding.Key) == binding.Action)
        {
            if (binding.Command)
            {
                binding.Command->Execute();
            }
        }
    }

}

void vkr::input::InputManager::Init(GLFWwindow* window)
{
    m_CommandBindings.clear();
    m_MouseCommands.clear();


    // Set the InputManager instance as the user pointer for the window
    glfwSetWindowUserPointer(window, this);

	// Set the cursor pos callback
    glfwSetCursorPosCallback(window, [](GLFWwindow* window, double xpos, double ypos) {
        auto* inputManager = static_cast<InputManager*>(glfwGetWindowUserPointer(window));
        if (inputManager)
            inputManager->CursorPositionCallback(window, xpos, ypos);
        });

}

void vkr::input::InputManager::BindCommand(const std::string& name, int action, int key, std::unique_ptr<vkr::Command> command)  
{  
    auto binding = CmdBinding{ };
	binding.Key = key;
	binding.Action = action;
	binding.Command = std::move(command);

    m_CommandBindings.emplace(std::make_pair(name, std::move(binding)));  
}

void vkr::input::InputManager::CursorPositionCallback(GLFWwindow* window, double xpos, double ypos)
{
    if (m_MouseInput.FirstMouseMove)
    {
        m_MouseInput.LastX = xpos;
        m_MouseInput.LastY = ypos;
        m_MouseInput.FirstMouseMove = false;
        return;
    }

    double deltaX = xpos - m_MouseInput.LastX;
    double deltaY = ypos - m_MouseInput.LastY;

    m_MouseInput.LastX = xpos;
    m_MouseInput.LastY = ypos;

    for (auto& command : m_MouseCommands)
    {
        if (command)
        {
            command->Execute(deltaX, deltaY);
        }
    }
}

void vkr::input::InputManager::RemoveCommand(const std::string& name)
{
	m_CommandBindings.erase(name);
}

void vkr::input::InputManager::ToggleCursor(GLFWwindow* window, bool enable)
{
    if (enable)
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    else
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}
