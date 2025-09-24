#include "Window.h"

#include <glew/glew.h>
#include <GLFW/glfw3.h>
#include <ImGui/imgui.h>

#include "InputHandler.h"
#include "core/error/FatalError.h"


namespace core
{
	void WindowResizeCallback(GLFWwindow* windowHandle, int32 width, int32 height)
	{
		Window* window = static_cast<Window*>(glfwGetWindowUserPointer(windowHandle));
		window->m_Width = width;
		window->m_Height = height;

		window->CallWindowResizeCallbacks(width, height);
	}

	void WindowContentScaleCallback(GLFWwindow* windowHandle, float32 xscale, float32 yscale)
	{
		Window* window = static_cast<Window*>(glfwGetWindowUserPointer(windowHandle));
		window->m_ContentScaleX = xscale;
		window->m_ContentScaleY = yscale;

		// Set the global font scale for ImGui.
		ImGui::GetIO().FontGlobalScale = glm::max(xscale, yscale);
	}

	Window::Window(uint32 width, uint32 height, string title)
	{
		// Set the window variables.
		glfwWindowHint(GLFW_SAMPLES, 4);				// 4x antialiasing
		glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
		glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
		glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // To make MacOS happy; should not be needed
		glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE); // We don't want the old OpenGL 
		glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

		// Construct the window.
		m_WindowHandle = glfwCreateWindow(width, height, title.c_str(), NULL, NULL);
		if (!m_WindowHandle)
		{
			ERROR("Failed to create GLFW window.");
		}

		// Make the window the current context.
		glfwMakeContextCurrent(m_WindowHandle);

		// Load OpenGL for the current context.
		GLenum status = glewInit();
		if (status != GLEW_OK)
		{
			ERROR("Failed to initialize glew (%d).", status);
		}

		glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

		// Set the input modes.
		glfwSetInputMode(m_WindowHandle, GLFW_STICKY_KEYS, GL_TRUE);
		glfwSetInputMode(m_WindowHandle, GLFW_CURSOR, GLFW_CURSOR_NORMAL);

		glfwSwapInterval(0);

		// Add a reference to the window.
		glfwSetWindowUserPointer(m_WindowHandle, this);

		glfwGetWindowSize(m_WindowHandle, &m_Width, &m_Height);
		glfwGetWindowContentScale(m_WindowHandle, &m_ContentScaleX, &m_ContentScaleY);

		// Set callbacks for window size.
		glfwSetWindowSizeCallback(m_WindowHandle, WindowResizeCallback);
		glfwSetWindowContentScaleCallback(m_WindowHandle, WindowContentScaleCallback);
	}

	Window::~Window()
	{
		glfwDestroyWindow(m_WindowHandle);
	}

	void Window::Update()
	{
		//// Make the window the current context.
		//// Only necessary when using multiple windows.
		//glfwMakeContextCurrent(m_WindowHandle);

		glfwSwapBuffers(m_WindowHandle);
		glfwPollEvents();

		// Only update if exists.
		if (m_InputHandler) m_InputHandler->Update();
	}

	bool Window::ShouldClose()
	{
		return glfwWindowShouldClose(m_WindowHandle);
	}

	void Window::SignalClose()
	{
		glfwSetWindowShouldClose(m_WindowHandle, true);
	}

	GLFWwindow* Window::GetHandle()
	{
		return m_WindowHandle;
	}

	void Window::InitializeInputHandler()
	{
		m_InputHandler = std::make_unique<InputHandler>(m_WindowHandle);
	}

	InputHandler& Window::GetInputHandler()
	{
		return *m_InputHandler;
	}

	void Window::RegisterWindowResizeCallback(void* ptr, std::function<void(void*, int32, int32)> callback)
	{
		m_WindowResizeCallbacks[ptr] = callback;
	}

	void Window::DeregisterWindowResizeCallback(void* ptr)
	{
		m_WindowResizeCallbacks.erase(ptr);
	}

	void Window::ClearWindowResizeCallbacks()
	{
		m_WindowResizeCallbacks.clear();
	}

	void Window::CallWindowResizeCallbacks(int32 windowWidth, int32 windowHeight)
	{
		for (auto& keyvalue : m_WindowResizeCallbacks)
		{
			keyvalue.second(keyvalue.first, windowWidth, windowHeight);
		}
	}

	void Window::HideCursor()
	{
		glfwSetInputMode(m_WindowHandle, GLFW_CURSOR, GLFW_CURSOR_HIDDEN);

	}

	void Window::EnableCursor()
	{
		glfwSetInputMode(m_WindowHandle, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
	}

	void Window::Maximize()
	{
		glfwMaximizeWindow(m_WindowHandle);
	}

}; // End of namespace core.