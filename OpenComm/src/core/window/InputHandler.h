#pragma once
#include "types.h"

#include <glew/glew.h>
#include <glfw/glfw3.h>

#include <vector>

namespace core
{

	enum class Key : int32
	{
		Unknown = GLFW_KEY_UNKNOWN,
		Space = GLFW_KEY_SPACE,
		Aposthrophe = GLFW_KEY_APOSTROPHE,
		Comma = GLFW_KEY_COMMA,
		Minus = GLFW_KEY_MINUS,
		Period = GLFW_KEY_PERIOD,
		Slash = GLFW_KEY_SLASH,
		Zero = GLFW_KEY_0,
		One = GLFW_KEY_1,
		Two = GLFW_KEY_2,
		Three = GLFW_KEY_3,
		Four = GLFW_KEY_4,
		Five = GLFW_KEY_5,
		Six = GLFW_KEY_6,
		Seven = GLFW_KEY_7,
		Eight = GLFW_KEY_8,
		Nine = GLFW_KEY_9,
		SemiColon = GLFW_KEY_SEMICOLON,
		Equal = GLFW_KEY_EQUAL,
		A = GLFW_KEY_A,
		B = GLFW_KEY_B,
		C = GLFW_KEY_C,
		D = GLFW_KEY_D,
		E = GLFW_KEY_E,
		F = GLFW_KEY_F,
		G = GLFW_KEY_G,
		H = GLFW_KEY_H,
		I = GLFW_KEY_I,
		J = GLFW_KEY_J,
		K = GLFW_KEY_K,
		L = GLFW_KEY_L,
		M = GLFW_KEY_M,
		N = GLFW_KEY_N,
		O = GLFW_KEY_O,
		P = GLFW_KEY_P,
		Q = GLFW_KEY_Q,
		R = GLFW_KEY_R,
		S = GLFW_KEY_S,
		T = GLFW_KEY_T,
		U = GLFW_KEY_U,
		V = GLFW_KEY_V,
		W = GLFW_KEY_W,
		X = GLFW_KEY_X,
		Y = GLFW_KEY_Y,
		Z = GLFW_KEY_Z,
		LeftBracket = GLFW_KEY_LEFT_BRACKET,
		BackSlash = GLFW_KEY_BACKSLASH,
		RightBracket = GLFW_KEY_RIGHT_BRACKET,
		GraveAccent = GLFW_KEY_GRAVE_ACCENT,
		World1 = GLFW_KEY_WORLD_1,
		World2 = GLFW_KEY_WORLD_2,
		Escape = GLFW_KEY_ESCAPE,
		Enter = GLFW_KEY_ENTER,
		Tab = GLFW_KEY_TAB,
		BackSpace = GLFW_KEY_BACKSPACE,
		Instert = GLFW_KEY_INSERT,
		Delete = GLFW_KEY_DELETE,
		Right = GLFW_KEY_RIGHT,
		Left = GLFW_KEY_LEFT,
		Down = GLFW_KEY_DOWN,
		Up = GLFW_KEY_UP,
		PageUp = GLFW_KEY_PAGE_UP,
		PageDown = GLFW_KEY_PAGE_DOWN,
		Home = GLFW_KEY_HOME,
		End = GLFW_KEY_END,
		CapsLock = GLFW_KEY_CAPS_LOCK,
		ScrollLock = GLFW_KEY_SCROLL_LOCK,
		NumLock = GLFW_KEY_NUM_LOCK,
		PrintScreen = GLFW_KEY_PRINT_SCREEN,
		KeyPause = GLFW_KEY_PAUSE,
		F1 = GLFW_KEY_F1,
		F2 = GLFW_KEY_F2,
		F3 = GLFW_KEY_F3,
		F4 = GLFW_KEY_F4,
		F5 = GLFW_KEY_F5,
		F6 = GLFW_KEY_F6,
		F7 = GLFW_KEY_F7,
		F8 = GLFW_KEY_F8,
		F9 = GLFW_KEY_F9,
		F10 = GLFW_KEY_F10,
		F11 = GLFW_KEY_F11,
		F12 = GLFW_KEY_F12,
		F13 = GLFW_KEY_F13,
		F14 = GLFW_KEY_F14,
		F15 = GLFW_KEY_F15,
		F16 = GLFW_KEY_F16,
		F17 = GLFW_KEY_F17,
		F18 = GLFW_KEY_F18,
		F19 = GLFW_KEY_F19,
		F20 = GLFW_KEY_F20,
		F21 = GLFW_KEY_F21,
		F22 = GLFW_KEY_F22,
		F23 = GLFW_KEY_F23,
		F24 = GLFW_KEY_F24,
		F25 = GLFW_KEY_F25,
		KP0 = GLFW_KEY_KP_0,
		KP1 = GLFW_KEY_KP_1,
		KP2 = GLFW_KEY_KP_2,
		KP3 = GLFW_KEY_KP_3,
		KP4 = GLFW_KEY_KP_4,
		KP5 = GLFW_KEY_KP_5,
		KP6 = GLFW_KEY_KP_6,
		KP7 = GLFW_KEY_KP_7,
		KP8 = GLFW_KEY_KP_8,
		KP9 = GLFW_KEY_KP_9,
		KPDeicmal = GLFW_KEY_KP_DECIMAL,
		KPDivice = GLFW_KEY_KP_DIVIDE,
		KPMultiply = GLFW_KEY_KP_MULTIPLY,
		KPSubtract = GLFW_KEY_KP_SUBTRACT,
		KPAdd = GLFW_KEY_KP_ADD,
		KPEnter = GLFW_KEY_KP_ENTER,
		KPEqual = GLFW_KEY_KP_EQUAL,
		LeftShift = GLFW_KEY_LEFT_SHIFT,
		LeftControl = GLFW_KEY_LEFT_CONTROL,
		LeftAlt = GLFW_KEY_LEFT_ALT,
		LeftSuper = GLFW_KEY_LEFT_SUPER,
		RightShift = GLFW_KEY_RIGHT_SHIFT,
		RightControl = GLFW_KEY_RIGHT_CONTROL,
		RightAlt = GLFW_KEY_RIGHT_ALT,
		Rightsuper = GLFW_KEY_RIGHT_SUPER,
		KeyMenu = GLFW_KEY_MENU
	};

	enum class KeyState : uint8
	{
		Release = 0,
		Down = 1 << 0,
		Pressed = 1 << 1
	};

	enum class MouseButton : uint32
	{
		Left = GLFW_MOUSE_BUTTON_LEFT,
		Right = GLFW_MOUSE_BUTTON_RIGHT,
		Middle = GLFW_MOUSE_BUTTON_MIDDLE,
		Four = GLFW_MOUSE_BUTTON_4,
		Five = GLFW_MOUSE_BUTTON_5,
		Six = GLFW_MOUSE_BUTTON_6,
		Seven = GLFW_MOUSE_BUTTON_7,
		Eight = GLFW_MOUSE_BUTTON_8
	};

	struct KeyStroke
	{
		Key key;
		KeyState keyState;
	};

	/*
	* Represents a combination of keys being pressed.
	*/
	struct KeyCombo
	{
		/*
		* Keys for which we check if they are being pressed.
		*/
		std::vector<KeyStroke> keyStrokes;

		/*
		* Initializes the keys list.
		* @param[in] k			List containing the keys corresponding to the key-combo.
		*/
		KeyCombo(std::initializer_list<KeyStroke> k) : keyStrokes(k) {}
	};


	class InputHandler
	{

	private:

		/*
		* Stores the current key state for each key by their index.
		*/
		std::vector<KeyState> m_CurrentKeyStates;
		/*
		* Stores the previous key state for each key by their index.
		*/
		std::vector<KeyState> m_PreviousKeyStates;

		/*
		* Stores the current mouse button state for each button by their index.
		*/
		std::vector<KeyState> m_CurrentMouseButtonStates;
		/*
		* Stores the previous mouse button state for each button by their index.
		*/
		std::vector<KeyState> m_PreviousMouseButtonStates;

		/*
		* Current and previous cursor x coordinates.
		*/
		float64 m_CursorXCurrent, m_CursorXPrevious;
		/*
		* Current and previous cursor y coordinates.
		*/
		float64 m_CursorYCurrent, m_CursorYPrevious;

	public:

		/*
		* Initialize the Input object for a specific window.
		*/
		InputHandler(GLFWwindow* window);

		/*
		* Update the key states for each of the keys and mouse buttons.
		*/
		void Update();

		/*
		* Handles GLFW's input key callback function for updating the input state accordingly.
		*/
		void HandleInputKeyCallback(Key key, int32 action);
		/*
		* Handles GLFW's input mouse button callback function for updating the input state accordingly.
		*/
		void HandleInputMouseButtonCallback(int32 button, int32 action);
		/*
		* Handles GLFW's input cursor pos callback function for updating the cursor position.
		*/
		void HandleCursorPosCallback(float64 x, float64 y);

		/*
		* Check if a key is being held down.
		* @Param[in] key			Key to check.
		* @returns					True if key is held down.
		*/
		bool KeyDown(Key key);
		/*
		* Check if a key is pressed.
		* @param[in] key			Key to check.
		* @returns					True if key is pressed.
		*/
		bool KeyPressed(Key key);
		/*
		* Checks if a key is not pressed or held-down.
		* @param[in] key		The key to check.
		* @returns				True if the key is not being pressed or held-down.
		*/
		bool KeyUp(Key key);

		/*
		* Check if a mouse button is being held down.
		* @Param[in] button			Button to check.
		* @returns					True if button is held down.
		*/
		bool MouseButtonDown(MouseButton button);
		/*
		* Check if a mouse button is pressed.
		* @param[in] button			Button to check.
		* @returns					True if button is pressed.
		*/
		bool MouseButtonPressed(MouseButton button);
		/*
		* Checks if a mouse button is not pressed or held-down.
		* @param[in] button			Button to check.
		* @returns					True if the button is not being pressed or held-down.
		*/
		bool MouseButtonUp(MouseButton button);

		/*
		* Check if the key combination is being pressed.
		* @param[in] keyCombo			Combination of keys to check for.
		*/
		bool MatchesCombo(const KeyCombo& keyCombo);

		/*
		* Set the cursor position.
		*/
		void SetCursorPosition(float32 x, float32 y);

		/*
		* Retrieve the current cursor position in screen coordinates.
		*/
		void CursorPosition(int32& x, int32& y);
		/*
		* Retrieve the cursor movement between the current and previous frame.
		*/
		void CursorMovement(float32& x, float32& y);
	};


}; // End of namespace core.