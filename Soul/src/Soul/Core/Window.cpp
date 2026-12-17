#include "Window.h"
#include <Backend/GLFWwindow/GLFWPlatformWindow.h>

namespace Soul {

	Scope<Window> Window::Create(const WindowProps& props)
	{
		return CreateScope<GLFWPlatformWindow>(props);
	}

}