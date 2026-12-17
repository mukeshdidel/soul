#pragma once
#include <Soulpch.h>


namespace Soul
{


    class VirtualFileSystem;
    class ProjectManager;
    class ProjectContext;

    class Application
    {
    public:
        Application(const std::vector<std::string>& args);
        virtual ~Application();

        void Run();
        void Close();

        //void PushLayer(/* Layer* layer */);
        //void PushOverlay(/* Layer* overlay */);

        //Window& GetWindow();

        //VirtualFileSystem& GetVFS();
        //ProjectManager& GetProjectManager();

        //ProjectContext* GetActiveProject() const;

    protected:
        virtual void OnInit();
        virtual void OnShutdown();

        virtual void OnUpdate(float deltaTime);
        virtual void OnRender();

    private:
        void Initialize();
        void Shutdown();

    private:
        std::vector<std::string> m_Args;

        //Scope<Window> m_Window;
        //Scope<LayerStack> m_LayerStack;

        //Scope<VirtualFileSystem> m_VFS;
        //Scope<ProjectManager> m_ProjectManager;

        bool m_Running = true;
        bool m_Initialized = false;
    };
}
