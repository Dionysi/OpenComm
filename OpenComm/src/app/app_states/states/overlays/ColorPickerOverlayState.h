#pragma once
#include "../AppState.h"
#include <functional>
#include <ImGui/imgui.h>

namespace app
{

	struct ColorPickerOverlayStateParams
	{
		/*
		* Popup overlay window title.
		*/
		string title;
		/*
		* Initial color to display.
		*/
		uint32 color;

		/*
		* Callback function for when the user presses the OK button.
		* @param[in] string				Input text.
		*/
		std::function<void(uint32)> onContinue;
		/*
		* Callback function for when the user pressed the cancel button.
		*/
		std::function<void()> onCancel;

	}; // End of struct ColorPickerOverlayStateParams.

	/*
	* Displays an overlay warning the user for any unsaved changes.
	*/
	class ColorPickerOverlayState : public AppState
	{

	private:
		/*
		* Parameters passed before opening popup.
		*/
		ColorPickerOverlayStateParams m_Params;

		/*
		* Stores color as ImVec4.
		*/
		ImVec4 m_ColorI4;

		/*
		* Indicates if the popup was opened.
		*/
		bool m_PopupOpen = false;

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

		ColorPickerOverlayState(ColorPickerOverlayStateParams params);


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

	}; // End of class ColorPickerOverlayState.


}; // End of namespace app.