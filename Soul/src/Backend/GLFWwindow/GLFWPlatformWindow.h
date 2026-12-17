#pragma once

#include <Soul/Core/Window.h>


#include <GLFW/glfw3.h>

namespace Soul {

	class GLFWPlatformWindow : public Window {

	public:
		GLFWPlatformWindow(const WindowProps& props);
		virtual ~GLFWPlatformWindow();

		void OnUpdate() override;

		virtual uint32_t GetWidth() const override { return m_Data.Width; }
		virtual uint32_t GetHeight() const override { return m_Data.Height; }


		// window attribs
		void SetEventCallback(const EventCallbackFn& callback) override;
		void SetVSync(bool enabled) override;
		bool IsVSync() const override;
		double GetTime() const;

		virtual void* GetNativeWindow() const override { return m_Window; }

	private:
		virtual void Init(const WindowProps& props);
		virtual void Shutdown();

	private:

		GLFWwindow* m_Window;


		struct WindowData {
			std::string Title;
			uint32_t Width, Height;
			bool VSync;
			EventCallbackFn EventCallback;
		};

		WindowData m_Data;



	};

}