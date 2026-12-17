
#pragma once

#include <Soulpch.h>

#include <Soul/Core/Window.h>

// Events
#include <Soul/Event/Event.h>
#include <Soul/Event/EventDispatcher.h>
#include <Soul/Event/ApplicationEvent.h>


namespace Soul {

    class Application
    {
    public:
        Application(
            const std::vector<std::string>& args,
            const std::string& name = "Soul Application"
        );

        virtual ~Application();

        void Run();
        void OnEvent(Event& event);
        void Close();

        inline static Application& Get() { return *s_Instance; }

        inline Window& GetWindow() { return *m_Window; }

        inline const std::vector<std::string>& GetCommandLineArgs() const
        {
            return m_CommandLineArgs;
        }

        // Push layers and overlays later.

    private:
        bool OnWindowClose(WindowCloseEvent& e);
        bool OnWindowResize(WindowResizeEvent& e);

    private:
        bool m_IsRunning = true;
        bool m_Minimized = false;

        float m_LastFrameTime = 0.0f;

        std::string m_Name;
        std::vector<std::string> m_CommandLineArgs;

        Scope<Window> m_Window;

        // LayerStack m_LayerStack;

    private:
        static Application* s_Instance;
    };

    Application* CreateApplication(
        const std::vector<std::string>& args
    );

}
