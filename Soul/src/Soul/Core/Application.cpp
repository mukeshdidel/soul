#include <Soulpch.h>
#include "Application.h"


//#include <Soul/Renderer/Renderer.h>
//#include <Soul/Assets/AssetManager.h>
#include <Soul/Event/EventDispatcher.h>
#include <Soul/Event/ApplicationEvent.h>



namespace Soul {


	Application* Application::s_Instance = nullptr;


	Application::Application(const std::string& name)
	{
		s_Instance = this;

		m_Window = Window::Create(WindowProps(name));
		m_Window->SetEventCallback(
			[this](Event& e) { this->OnEvent(e); }
		);

		//RenderSettings settings;
		//settings.Width = static_cast<uint32_t>(m_Window->GetWidth());
		//settings.Height = static_cast<uint32_t>(m_Window->GetHeight());

		//Renderer::Init(settings);

		//AssetManager::Init();

	}



	Application::~Application()
	{
	}


	void Application::Run()
	{
		while (m_IsRunning) {

			float time = m_Window->GetTime();
			float timeStep = time - m_LastFrameTime;
			m_LastFrameTime = time;

			if (!m_Minimized)
			{
				{

					for (Layer* layer : m_LayerStack)
						layer->OnUpdate(timeStep);
				}
			}
			m_Window->OnUpdate();
		}
	}

	void Application::OnEvent(Event& event)
	{

		EventDispatcher dispatcher(event);
		dispatcher.Dispatch<WindowCloseEvent>([this](WindowCloseEvent& e) {
			return this->OnWindowClose(e);
			});
		dispatcher.Dispatch<WindowResizeEvent>([this](WindowResizeEvent& e) {
			return this->OnWindowResize(e);
			});


		for (auto it = m_LayerStack.end(); it != m_LayerStack.begin(); )
		{
			(*--it)->OnEvent(event);
			if (event.Handled)
				break;
		}

	}

	void Application::Close()
	{
		m_IsRunning = false;
	}

	void Application::PushLayer(Layer* layer)
	{
		m_LayerStack.PushLayer(layer);
		layer->OnAttach();
	}

	void Application::PushOverlay(Layer* overlay)
	{
		m_LayerStack.PushOverlay(overlay);
		overlay->OnAttach();
	}

	void Application::PopLayer(Layer* layer)
	{
		m_LayerStack.PopLayer(layer);
		layer->OnDetach();
	}

	void Application::PopOverlay(Layer* overlay)
	{
		m_LayerStack.PopOverlay(overlay);
		overlay->OnDetach();
	}

	bool Application::OnWindowClose(WindowCloseEvent& e)
	{
		Close();
		return true;
	}

	bool Application::OnWindowResize(WindowResizeEvent& e)
	{
		if (e.GetHeight() == 0 || e.GetWidth() == 0)
		{
			m_Minimized = true;
			return false;
		}

		m_Minimized = false;


		// Keeps the swap chain target (and so the viewport) the size of the window.
		// Every other render target follows by itself in the next frame.
		Renderer::OnViewportResize(e.GetWidth(), e.GetHeight());


		return false;
	}


}