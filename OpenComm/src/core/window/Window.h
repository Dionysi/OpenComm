#pragma once
#include "types.h"


// Forward declaration to avoid including heavy headers
struct GLFWwindow;


namespace core
{
	class InputHandler;

	/*
	* Abstraction for creating a GLFW window. Before creating a window, InitWindowSystem should be called.
	* At application termination, TerminateWindowSystem should be called.
	*/
	class Window
	{

	private:
		
		/*
		* Handle to the GLFW window.
		*/
		GLFWwindow* m_WindowHandle = nullptr;

		/*
		* Inputhandler associated with the window.
		*/
		std::unique_ptr<InputHandler> m_InputHandler;

	public:

		/*
		* Window width and height.
		*/
		int32 m_Width, m_Height;
		/*
		* Window content scale.
		*/
		float32 m_ContentScaleX, m_ContentScaleY;

		/*
		* Initializes the window using the glfw library.
		* @param[in] width		Initial window width.
		* @param[in] height		Initial window height.
		* @param[in] title		Window title.
		*/
		Window(uint32 width, uint32 height, string title);
		/*
		* Destroys the window and frees any previously allocated resources.
		*/
		~Window();

		/*
		* Call in the main update function to properly swap the frame buffers and poll for input events.
		*/
		void Update();

		/*
		* Indicates whether the window was signalled to be closed.
		*/
		bool ShouldClose();
		/*
		* Signal the window to close.
		*/
		void SignalClose();

		/*
		* Retrieve the raw GLFW window handle.
		*/
		GLFWwindow* GetHandle();

		/*
		* Initializes the input handler for the window.
		*/
		void InitializeInputHandler();
		/*
		* Retrieve the input handler for the window.
		*/
		InputHandler& GetInputHandler();
	};


}; // End of namespace core.