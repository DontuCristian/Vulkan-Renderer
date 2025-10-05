#include "App.h"

#include <iostream>
#include <stdexcept>
#include <glm/ext/matrix_transform.hpp>
#include "ResourceManager.h"
#include "InputManager.h"
#include "MoveCommand.h"
#include "RotateCommand.h"
#include "ZoomCommand.h"
#include "Light.h"
#include "Camera.h"
#include "DescriptorManager.h"

void App::Run() {
    InitWindow();
    InitVulkan();
    CreateScene();
    MainLoop();
    Cleanup();
}

void App::InitWindow() {
    glfwInit();
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
	glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

    m_Window = glfwCreateWindow(WIDTH, HEIGHT, "Vulkan Renderer", nullptr, nullptr);
	vkr::input::InputManager::GetInstance().Init(m_Window);
}

void App::InitVulkan() 
{
	m_Context = new vkr::Context::VulkanContext();
	m_Renderer = new vkr::Renderer();

    m_Context->Init(m_Window);
    vkr::descriptors::DescriptorManager::GetInstance().Init(m_Context);
    m_Renderer->Init(m_Window, m_Context);
    m_Renderer->CreatePipeline(new vkr::Pipeline(m_Context, m_Renderer, "../shaders/geometry.vert.spv", "../shaders/geometry.frag.spv", vkr::PipelineType::GPass), vkr::PipelineType::GPass);
	m_Renderer->CreatePipeline(new vkr::Pipeline(m_Context, m_Renderer, "../shaders/geometry.vert.spv", "../shaders/prepass.frag.spv", vkr::PipelineType::DepthPrepass), vkr::PipelineType::DepthPrepass);
	m_Renderer->CreatePipeline(new vkr::Pipeline(m_Context, m_Renderer, "../shaders/shader.vert.spv", "../shaders/shader.frag.spv", vkr::PipelineType::Fullpass), vkr::PipelineType::Fullpass);
    m_Renderer->CreatePipeline(new vkr::Pipeline(m_Context, m_Renderer, "../shaders/shader.vert.spv", "../shaders/blitpass.frag.spv", vkr::PipelineType::BlitPass), vkr::PipelineType::BlitPass);
    vkr::ResourceManager::GetInstance().Init(m_Renderer, m_Context, m_Renderer->GetPipeline(vkr::PipelineType::GPass));

    m_LastFrameTime = std::chrono::high_resolution_clock::now();
}

void App::CreateScene() 
{
	vkr::LightManager::GetInstance().AddDirectionalLight(glm::vec3(0.0f, -1.0f, 0.0f), glm::vec3(1.0f, 1.0f, 1.0f), 1.f);

    vkr::LightManager::GetInstance().AddPointLight(glm::vec3(8.f,0.5f,0.f),glm::vec3(1.f,1.f,1.f),300, 4);
    vkr::LightManager::GetInstance().AddPointLight(glm::vec3(0.f, 0.5f,0.f), glm::vec3(1.f, 0.f, 0.f), 300, 4);
    vkr::LightManager::GetInstance().AddPointLight(glm::vec3(-8.f, 0.5f, 0.f), glm::vec3(0.f, 1.f, 0.f), 300, 4);

	m_RenderObjects = vkr::ResourceManager::GetInstance().LoadGLTFObjects("models/Sponza/glTF","Sponza.gltf");

    //m_RenderObjects = std::move(vkr::ResourceManager::GetInstance().LoadObjObjects("models", "sponza.obj"));

    m_pCamera = new vkr::Camera(0.f, 1.f, 0.f);

    vkr::input::InputManager::GetInstance().BindCommand("MoveForward", GLFW_PRESS, GLFW_KEY_W,          std::make_unique<vkr::MoveCommmand>(m_pCamera, glm::vec3(0.f, 0.f, -1.f)));
    vkr::input::InputManager::GetInstance().BindCommand("MoveBackward", GLFW_PRESS, GLFW_KEY_S,         std::make_unique<vkr::MoveCommmand>(m_pCamera, glm::vec3(0.f, 0.f, 1.f)));
    vkr::input::InputManager::GetInstance().BindCommand("MoveLeft", GLFW_PRESS, GLFW_KEY_A,             std::make_unique<vkr::MoveCommmand>(m_pCamera, glm::vec3(-1.f, 0.f, 0.f)));
	vkr::input::InputManager::GetInstance().BindCommand("MoveRight", GLFW_PRESS, GLFW_KEY_D,            std::make_unique<vkr::MoveCommmand>(m_pCamera, glm::vec3(1.f, 0.f, 0.f)));
	vkr::input::InputManager::GetInstance().BindCommand("MoveUp", GLFW_PRESS, GLFW_KEY_SPACE,           std::make_unique<vkr::MoveCommmand>(m_pCamera, glm::vec3(0.f, 1.f, 0.f)));
	vkr::input::InputManager::GetInstance().BindCommand("MoveDown", GLFW_PRESS, GLFW_KEY_LEFT_CONTROL,  std::make_unique<vkr::MoveCommmand>(m_pCamera, glm::vec3(0.f, -1.f, 0.f)));	
    vkr::input::InputManager::GetInstance().BindCommand("ZoomIn", GLFW_PRESS, GLFW_KEY_UP, std::make_unique<vkr::ZoomCommand>(m_pCamera, 2.0f, true));
    vkr::input::InputManager::GetInstance().BindCommand("ZoomOut", GLFW_PRESS, GLFW_KEY_DOWN, std::make_unique<vkr::ZoomCommand>(m_pCamera, 2.0f, false));
    vkr::input::InputManager::GetInstance().AddMouseCommand(std::make_unique<vkr::RotateCommand>(m_pCamera, 0.01f));
}

void App::Update() 
{
    // FPS Calculation
    auto currentTime = std::chrono::high_resolution_clock::now();
    m_ElapsedTime += currentTime - m_LastFrameTime;
    float deltaTime = std::chrono::duration<float>(currentTime - m_LastFrameTime).count();
    m_LastFrameTime = currentTime;
    m_FrameCount++;


    if (m_ElapsedTime >= std::chrono::seconds(1)) {
        m_FPS = m_FrameCount / m_ElapsedTime.count();
        m_FrameCount = 0;
        m_ElapsedTime = std::chrono::duration<float>(0);
        std::cout << "FPS: " << m_FPS << std::endl;
    }

    //Update the render objects
    //for (auto& obj : m_RenderObjects)
    //{
    //    obj.Update(deltaTime);
    //}

    m_pCamera->Update(deltaTime);
}

void App::Render()
{
    int frameIdx = m_Renderer->BeginFrame();
    if (frameIdx == -1) return;

    m_Renderer->UpdateUniformBuffer(*m_pCamera);

    VkCommandBuffer cmdBuffer = m_Renderer->GetCurrentCommandBuffer();

    // Depth Prepass
    m_Renderer->BeginDepthPrepass();
    for (auto* obj : m_RenderObjects)
        obj->Render(cmdBuffer, frameIdx, vkr::PipelineType::DepthPrepass);
    m_Renderer->EndDepthPrepass();

    // GPass
    m_Renderer->BeginGBufferPass();
    for (auto* obj : m_RenderObjects)
        obj->Render(cmdBuffer, frameIdx, vkr::PipelineType::GPass);
    m_Renderer->EndGBufferPass();

	//Fullpass
    m_Renderer->RenderFullScreenPass();

	//Blit Pass
	m_Renderer->RenderBlitPass(m_pCamera);

    m_Renderer->EndFrame();
}

void App::MainLoop() {
    while (!glfwWindowShouldClose(m_Window)) 
    {
		vkr::input::InputManager::GetInstance().ProcessInput(m_Window);

        Update();
        Render();

    }

    vkDeviceWaitIdle(m_Context->GetDevice());
}

void App::Cleanup() 
{

    for (int idx{}; idx < m_RenderObjects.size(); ++idx)
    {
        if (m_RenderObjects[idx])
        {
            delete m_RenderObjects[idx];
            m_RenderObjects[idx] = nullptr;
		}
    }

    if(m_pCamera)
    delete m_pCamera;

    if (m_Renderer)
        delete m_Renderer;

    if (m_Context)
        delete m_Context;
    
    glfwDestroyWindow(m_Window);
    glfwTerminate();
}