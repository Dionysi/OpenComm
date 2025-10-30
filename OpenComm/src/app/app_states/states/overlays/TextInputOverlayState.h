#pragma once
#include "../AppState.h"
#include <functional>

namespace app
{

	struct TextInputOverlayStateParams
	{
		/*
		* Popup overlay window title.
		*/
		string title;
		/*
		* Initial text to display.
		*/
		string text;
		/*
		* Maximum buffer input length.
		*/
		uint32 maxInputLength;

		/*
		* Label for the input text field.
		*/
		string inputTextLabel;

		/*
		* Callback function for when the user presses the OK button.
		* @param[in] string				Input text.
		*/
		std::function<void(string)> onContinue;
		/*
		* Callback function for when the user pressed the cancel button.
		*/
		std::function<void()> onCancel;

	}; // End of struct TextInputOverlayStateParams.

	/*
	* Displays an overlay warning the user for any unsaved changes.
	*/
	class TextInputOverlayState : public AppState
	{

	private:
		TextInputOverlayStateParams m_Params;

		/*
		* Indicates if the popup was opened.
		*/
		bool m_PopupOpen = false;

		/*
		* Buffer for maintaining text changes.
		*/
		string m_Buffer;

	protected:
		/*
		* Is called when the app switches to the app state.
		* @param[in, optional] usrPtr			State-specific data.
		*/
		void OnEnable(void* usrPtr = nullptr) override;
		/*
		* Is called when the app switches to a different app-state.
		* @param[in, optional] usrPtr			State-specific data.
		*/
		void OnDisable(void* usrPtr = nullptr) override;

	public:

		TextInputOverlayState(TextInputOverlayStateParams params);


		/*
		* Handles user-input for the state.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		* @returns					True if the state should intercept any user input logic for the lower-level states.
		*/
		bool HandleInput(float64 dt) override;
		/*
		* State application logic. Called once per frame.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Tick(float64 dt) override;
		/*
		* State generic drawing logic. Called once per frame.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Draw(float64 dt) override;
		/*
		* State graphical user interface drawing logic. Called once per frame.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		void Gui(float64 dt) override;

	}; // End of class TextInputOverlayState.


}; // End of namespace app.