#include <Soulpch.h>
#include "GLFWPlatformWindow.h"
#include <Soul/Event/ApplicationEvent.h>
#include <Soul/Event/Event.h>
#include <Soul/Event/KeyEvent.h>
#include <Soul/Event/MouseEvent.h>


#include <Soul/Core/Assert.h>




namespace Soul {


	static bool s_GLFWInitialized = false;

	GLFWPlatformWindow::GLFWPlatformWindow(const WindowProps& props)
	{
		Init(props);
	}

	GLFWPlatformWindow::~GLFWPlatformWindow()
	{
		Shutdown();
	}

	void GLFWPlatformWindow::OnUpdate()
	{
		glfwPollEvents();
	}


	void GLFWPlatformWindow::SetEventCallback(const EventCallbackFn& callback)
	{
		m_Data.EventCallback = callback;
	}

	void GLFWPlatformWindow::SetVSync(bool enabled)
	{
		m_Data.VSync = enabled;
	}

	bool GLFWPlatformWindow::IsVSync() const
	{
		return m_Data.VSync;
	}

	double GLFWPlatformWindow::GetTime() const
	{
		return glfwGetTime();
	}

	void GLFWPlatformWindow::Init(const WindowProps& props)
	{
		m_Data.Title = props.Title;
		m_Data.Width = props.Width;
		m_Data.Height = props.Height;


		if (s_GLFWInitialized == false)
		{
			int success = glfwInit();
			SOUL_CORE_ASSERT(success,  "Could not initialize GLFW!");
			s_GLFWInitialized = true;
		}

		m_Window = glfwCreateWindow((int)props.Width, (int)props.Height, m_Data.Title.c_str(), nullptr, nullptr);


		glfwSetWindowUserPointer(m_Window, &m_Data);
		SetVSync(true);

		glfwSetInputMode(m_Window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);


		// glfw callbacks
		glfwSetWindowSizeCallback(m_Window, [](GLFWwindow* window, int width, int height) {
			WindowData& data = *(WindowData*)glfwGetWindowUserPointer(window);

			data.Width = width;
			data.Height = height;

			WindowResizeEvent event(width, height);
			data.EventCallback(event);

			});


		glfwSetWindowCloseCallback(m_Window, [](GLFWwindow* window) {
			WindowData& data = *(WindowData*)glfwGetWindowUserPointer(window);
			WindowCloseEvent event;
			data.EventCallback(event);
			});

		glfwSetKeyCallback(m_Window, [](GLFWwindow* window, int key, int scancode, int action, int mods) {
			WindowData& data = *(WindowData*)glfwGetWindowUserPointer(window);
			switch (action)
			{
			case GLFW_PRESS:
			{
				KeyPressedEvent event(key, 0);
				data.EventCallback(event);


				break;
			}
			case GLFW_RELEASE:
			{
				KeyReleasedEvent event(key);
				data.EventCallback(event);


				break;
			}
			case GLFW_REPEAT:
			{
				KeyPressedEvent event(key, 1);
				data.EventCallback(event);


				break;
			}
			}
			});

		glfwSetCharCallback(m_Window, [](GLFWwindow* window, unsigned int keycode) {
			WindowData& data = *(WindowData*)glfwGetWindowUserPointer(window);
			KeyTypedEvent event(keycode);
			data.EventCallback(event);
			});



		glfwSetCursorPosCallback(m_Window,
			[](GLFWwindow* window, double xPos, double yPos)
			{
				WindowData& data =
					*(WindowData*)glfwGetWindowUserPointer(window);

				MouseMovedEvent event(
					static_cast<float>(xPos),
					static_cast<float>(yPos)
				);

				data.EventCallback(event);

			}
		);


		glfwSetScrollCallback(m_Window, [](GLFWwindow* window, double xOffset, double yOffset) {
			WindowData& data = *(WindowData*)glfwGetWindowUserPointer(window);
			MouseScrolledEvent event((float)xOffset, (float)yOffset);
			data.EventCallback(event);
			});

		glfwSetMouseButtonCallback(m_Window, [](GLFWwindow* window, int button, int action, int mods) {
			WindowData& data = *(WindowData*)glfwGetWindowUserPointer(window);
			if (action == GLFW_PRESS) {
				MouseButtonPressedEvent event(button);
				data.EventCallback(event);
			}
			else if (action == GLFW_RELEASE) {
				MouseButtonReleasedEvent event(button);
				data.EventCallback(event);
			}
			});



	}

	void GLFWPlatformWindow::Shutdown()
	{
		glfwDestroyWindow(m_Window);
	}

}