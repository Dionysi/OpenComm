#pragma once
#include "types.h"
#include <map>
#include <functional>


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

		/*
		* Maintains the callback functions for when the window resizes.
		* @Key: arbitrary pointer, usually to the object registering the callback.
		* @Val: callback function, passes the key-value pointer, new window width and height.
		*/
		std::map<void*, std::function<void(void*, int32, int32)>> m_WindowResizeCallbacks;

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

		/*
		* Register a callback function for when the window resizes.
		* param[in] ptr				Pointer, typicaly to the object registering the callback.
		* @param[in] callback		Callback function that is called whenever the window resizes.
		*							The arguments passed are, respectively, the ptr parameter passed
		*							to identify the callback function, new window width, new window height.
		*/
		void RegisterWindowResizeCallback(void* ptr, std::function<void(void*, int32, int32)> callback);
		/*
		* Removes a specific callback from the window resize callbacks.
		* @param[in] ptr			Pointer that was passed when registering the callback.
		*/
		void DeregisterWindowResizeCallback(void* ptr);
		/*
		* Clear all window resize callback functions.
		*/
		void ClearWindowResizeCallbacks();
		/*
		* Call the window resize callback functions.
		* @param[in] windowWidth			New window width passed to the callback functions.
		* @param[in] windowHeight			New window height passed to the callback functions.
		*/
		void CallWindowResizeCallbacks(int32 windowWidth, int32 windowHeight);

		/*
		* Disable (hide) the cursor for infinite cursor movement. 
		*/
		void HideCursor();
		/*
		* Enable (show) the cursor for regular cursor interactions.
		*/
		void EnableCursor();

		/*
		* Sets the window to full screen.
		*/
		void Maximize();
	};


}; // End of namespace core.