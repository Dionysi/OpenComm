#include "InputHandler.h"

#include "Window.h"                     // Safe now
#include <ImGui/imgui.h>
#include <ImGui/imgui_impl_glfw.h>		// ImGui GLFW backend
#include <ImGui/imgui_impl_opengl3.h>	// ImGui OpenGL backend (if used)

#include "core/Debug/Log.h"
#include "OpenComm.h"

#define NUM_KEYS 1 << 9
#define NUM_MOUSE_BUTTONS 1 << 6

namespace core
{
	/* Operator functions for key states. */

	KeyState operator&(KeyState a, KeyState b)
	{
		return (KeyState)((int32)a & (int32)b);
	}

	KeyState operator|(KeyState a, KeyState b)
	{
		return (KeyState)((int32)a | (int32)b);
	}

	/* GLFW input callback functions. */

	void InputKeyCallback(GLFWwindow* windowHandle, int32 key, int32 scancode, int32 action, int32 mods)
	{
		// Skip unknown keys.
		if (key < 0) return;

		// Call glfw's input callback function.
		ImGuiIO& io = ImGui::GetIO();
		ImGui_ImplGlfw_KeyCallback(windowHandle, key, scancode, action, mods);

		// Let ImGui handle the keyboard input.
		if (io.WantCaptureKeyboard)
		{
			return;
		}

		// Update the corresponding Input object.
		Window* window = static_cast<Window*>(glfwGetWindowUserPointer(windowHandle));
		window->GetInputHandler().HandleInputKeyCallback(static_cast<Key>(key), action);
	}

	void InputMouseButtonCallback(GLFWwindow* windowHandle, int32 button, int32 action, int32 mods)
	{
		// Skip unknown buttons.
		if (button < 0) return;

		// Call glfw's input callback function.
		ImGuiIO& io = ImGui::GetIO();
		ImGui_ImplGlfw_MouseButtonCallback(windowHandle, button, action, mods);

		//// Let ImGui handle the keyboard input.
		//if (io.WantCaptureMouse)
		//{
		//	return;
		//}

		// Update the corresponding Input object.
		Window* window = static_cast<Window*>(glfwGetWindowUserPointer(windowHandle));
		window->GetInputHandler().HandleInputMouseButtonCallback(button, action);
	}

	void InputCursorPosCallback(GLFWwindow* windowHandle, float64 x, float64 y)
	{
		// Call glfw's input callback function.
		ImGuiIO& io = ImGui::GetIO();
		ImGui_ImplGlfw_CursorPosCallback(windowHandle, x, y);

		//// Let ImGui handle the keyboard input.
		//if (io.WantCaptureMouse)
		//{
		//	return;
		//}

		// Update the corresponding Input object.
		Window* window = static_cast<Window*>(glfwGetWindowUserPointer(windowHandle));
		window->GetInputHandler().HandleCursorPosCallback(x, y);
	}


	InputHandler::InputHandler(GLFWwindow* window)
	{
		m_CurrentKeyStates.resize(NUM_KEYS);
		m_PreviousKeyStates.resize(NUM_KEYS);

		m_CurrentMouseButtonStates.resize(NUM_MOUSE_BUTTONS);
		m_PreviousMouseButtonStates.resize(NUM_MOUSE_BUTTONS);

		glfwSetKeyCallback(window, InputKeyCallback);
		glfwSetMouseButtonCallback(window, InputMouseButtonCallback);
		glfwSetCursorPosCallback(window, InputCursorPosCallback);

		// Set the initial cursor positions.
		glfwGetCursorPos(window, &m_CursorXCurrent, &m_CursorYCurrent);
		glfwGetCursorPos(window, &m_CursorXPrevious, &m_CursorYPrevious);
	}

	void InputHandler::Update()
	{
		// Update key states.
		uint32* previousKeyStates = (uint32*)m_PreviousKeyStates.data();
		uint32* currentKeyStates = (uint32*)m_CurrentKeyStates.data();

		static const int32 lKeySize = NUM_KEYS >> 2;
		static const int32 keyMask = ((int32)KeyState::Pressed) << 24 | ((int32)KeyState::Pressed) << 16 | ((int32)KeyState::Pressed) << 8 | ((int32)KeyState::Pressed);

		for (int32 i = 0; i < lKeySize; i++)
		{
			// Update previous key states.
			((int32*)previousKeyStates)[i] = currentKeyStates[i];
			// Update current key states.
			currentKeyStates[i] &= (currentKeyStates[i] ^ keyMask);
		}

		// Update mouse button states.
		uint32* previousMouseButtonStates = (uint32*)m_PreviousMouseButtonStates.data();
		uint32* currentMouseButtonStates = (uint32*)m_CurrentMouseButtonStates.data();

		static const int32 lMouseButtonSize = NUM_MOUSE_BUTTONS >> 2;
		static const int32 mouseMask = ((int32)KeyState::Pressed) << 24 | ((int32)KeyState::Pressed) << 16 | ((int32)KeyState::Pressed) << 8 | ((int32)KeyState::Pressed);

		for (int32 i = 0; i < lMouseButtonSize; i++)
		{
			// Update previous button states.
			((int32*)previousMouseButtonStates)[i] = currentMouseButtonStates[i];
			// Update current button states.
			currentMouseButtonStates[i] &= (currentMouseButtonStates[i] ^ mouseMask);
		}

		// Update the mouse position.
		m_CursorXPrevious = m_CursorXCurrent;
		m_CursorYPrevious = m_CursorYCurrent;
	}

	void InputHandler::HandleInputKeyCallback(Key key, int32 action)
	{
		if (action == GLFW_RELEASE) m_CurrentKeyStates[static_cast<int32>(key)] = KeyState::Pressed;
		else if (action == GLFW_REPEAT) m_CurrentKeyStates[static_cast<int32>(key)] = KeyState::Down;
		else if (action == GLFW_PRESS) m_CurrentKeyStates[static_cast<int32>(key)] = KeyState::Down;
	}

	void InputHandler::HandleInputMouseButtonCallback(int32 button, int32 action)
	{
		// Key is released. 
		if (action == GLFW_RELEASE) m_CurrentMouseButtonStates[button] = KeyState::Pressed;
		else if (action == GLFW_REPEAT) m_CurrentMouseButtonStates[button] = KeyState::Down;
		else if (action == GLFW_PRESS) m_CurrentMouseButtonStates[button] = KeyState::Down;
	}

	void InputHandler::HandleCursorPosCallback(float64 x, float64 y)
	{
		m_CursorXCurrent = x;
		m_CursorYCurrent = y;
	}

	bool InputHandler::KeyDown(Key key)
	{
		int32 keycode = static_cast<int32>(key);
		return (int32)(m_PreviousKeyStates[keycode] & (KeyState::Down | KeyState::Pressed));
	}

	bool InputHandler::KeyPressed(Key key)
	{
		int32 keycode = static_cast<int32>(key);
		return (int32)(m_PreviousKeyStates[keycode] & KeyState::Pressed);
	}

	bool InputHandler::KeyUp(Key key)
	{
		int32 keycode = static_cast<int32>(key);
		return m_PreviousKeyStates[keycode] == KeyState::Release;
	}

	bool InputHandler::MouseButtonDown(MouseButton button)
	{
		int32 buttoncode = static_cast<int32>(button);
		return (int32)(m_PreviousMouseButtonStates[buttoncode] & (KeyState::Down | KeyState::Pressed));
	}

	bool InputHandler::MouseButtonPressed(MouseButton button)
	{
		int32 buttoncode = static_cast<int32>(button);
		return (int32)(m_PreviousMouseButtonStates[buttoncode] & KeyState::Pressed);
	}

	bool InputHandler::MouseButtonUp(MouseButton button)
	{
		int32 buttoncode = static_cast<int32>(button);
		return m_PreviousMouseButtonStates[buttoncode] == KeyState::Release;
	}

	bool InputHandler::MatchesCombo(const KeyCombo& keyCombo)
	{
		for (KeyStroke keyStroke : keyCombo.keyStrokes)
		{
			// Early out if any of the keys does not match the desired state.
			switch (keyStroke.keyState)
			{
			case KeyState::Down:
				if (!KeyDown(keyStroke.key))
					return false;
				break;
			case KeyState::Pressed:
				if (!KeyPressed(keyStroke.key))
					return false;
				break;
			case KeyState::Release:
				if (!KeyUp(keyStroke.key))
					return false;
				break;
			}
		}

		// All keys matched their desired states.
		return true;
	}

	void InputHandler::SetCursorPosition(float32 x, float32 y)
	{
		glfwSetCursorPos(OpenComm::Window().GetHandle(), x, y);
	}

	void InputHandler::CursorPosition(int32& x, int32& y)
	{
		x = (int32)m_CursorXCurrent, y = (int32)m_CursorYCurrent;
	}

	void InputHandler::CursorMovement(float32& x, float32& y)
	{
		x = m_CursorXCurrent - m_CursorXPrevious, y = m_CursorYCurrent - m_CursorYPrevious;
	}

}; // End of namespace core.