#pragma once
#include "../AppState.h"
#include <functional>

namespace app
{

	struct DropdownOverlayStateParams
	{
		/*
		* Popup window title.
		*/
		string title;

		/*
		* Label to display next to the dropdown widget.
		*/
		string dropdownLabel;

		/*
		* Options to display in the dropdown.
		*/
		std::vector<string> options;

		/*
		* Currently selected option.
		*/
		int32 selected;


		/*
		* Callback function for when the user presses the OK button.
		* @param[in] uint32							Selected option
		* @param[in] std::vector<string>			Option available in the dropdown.
		*/
		std::function<void(uint32, std::vector<string>)> onContinue;
		/*
		* Callback function for when the user pressed the cancel button.
		*/
		std::function<void()> onCancel;

	}; // End of struct DropdownOverlayStateParams.

	/*
	* Displays an overlay warning the user for any unsaved changes.
	*/
	class DropdownOverlayState : public AppState
	{

	private:
		DropdownOverlayStateParams m_Params;

		/*
		* Indicates if the popup was opened.
		*/
		bool m_PopupOpen = false;

		/*
		* Selected label index.
		*/
		int32 m_Selected = -1;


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

		DropdownOverlayState(DropdownOverlayStateParams params);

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

	}; // End of class DropdownOverlayState.


}; // End of namespace app.