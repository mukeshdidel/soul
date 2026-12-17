
#include <Soulpch.h>
#include "Application.h"

namespace Soul
{
    Application::Application(const std::vector<std::string>& args)
        : m_Args(args)
    {
        Initialize();
    }

    Application::~Application()
    {
        Shutdown();
    }

    void Application::Initialize()
    {
        //// 1. Create the window
        //m_Window = CreateScope<Window>();

        //// 2. Create the layer stack
        //m_LayerStack = CreateScope<LayerStack>();

        // 3. Create the VFS
        //m_VFS = CreateScope<VirtualFileSystem>();

        // 4. Initialize engine-level mounts
        // engine://
        // editor:// (when needed)
        // user://

        // 5. Create the ProjectManager
        // It uses the VFS to manage project mounts.
        //m_ProjectManager =
        //    CreateScope<ProjectManager>(*m_VFS);

        // 6. Initialize renderer and other required systems
        // Renderer::Init();

        // 7. Let the derived application initialize itself
        OnInit();

        m_Initialized = true;
    }

    void Application::Run()
    {
        while (m_Running)
        {
            // Poll window events
            //m_Window->OnUpdate();

            // Update application
            OnUpdate(0.0f);

            // Render
            OnRender();
        }
    }

    void Application::Close()
    {
        m_Running = false;
    }

    void Application::Shutdown()
    {
        if (!m_Initialized)
            return;

        OnShutdown();

        // Close active project before destroying VFS.
        //if (m_ProjectManager)
        //    m_ProjectManager->CloseProject();

        // Renderer::Shutdown();

        //m_ProjectManager.reset();
        //m_VFS.reset();

        //m_LayerStack.reset();
        //m_Window.reset();

        m_Initialized = false;
    }

    void Application::OnInit() {}
    void Application::OnShutdown() {}
    void Application::OnUpdate(float deltaTime) {}
    void Application::OnRender() {}
}
