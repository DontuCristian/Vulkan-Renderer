#pragma once
#include "VulkanContext.h"
#include "Renderer.h"
#include "Mesh.h"
#include "Texture.h"
#include "RenderObject.h"
#include "Material.h"
#include "Camera.h"

#include <vector>
#include <array>
#include <chrono>
#include <GLFW/glfw3.h>

class App {
public:
    void Run();
    void Cleanup();

private:
    void InitWindow();
    void InitVulkan();
    void MainLoop();

    void Update();
    void Render();
    void CreateScene();

    static void FramebufferResizeCallback(GLFWwindow* window, int width, int height);

private:
    GLFWwindow* m_Window{};

    vkr::Context::VulkanContext* m_Context{};
    vkr::Renderer* m_Renderer{};

    std::vector<vkr::RenderObject*> m_RenderObjects;

	vkr::Camera* m_pCamera{};

    const uint32_t WIDTH = 1000;
    const uint32_t HEIGHT = 700;

    // FPS counter
    std::chrono::time_point<std::chrono::high_resolution_clock> m_LastFrameTime{};
    std::chrono::duration<float> m_ElapsedTime{};
    int m_FrameCount{};
    float m_FPS{};
};