#pragma once
#include "../AppState.h"
#include <functional>

namespace app
{

	struct UnsavedChangesOverlayStateParams
	{
		/*
		* Pop-up window title.
		*/
		string title;
		/*
		* Pop-up window text.
		*/
		string text;

		/*
		* Callback function for when the user cancels the interaction.
		*/
		std::function<void()> onCancel;
		/*
		* Callback function for when the user presses the save-data option.
		*/
		std::function<void()> onContinueSave;
		/*
		* Callback function for when the user wants to continue without saving.
		*/
		std::function<void()> onContinueDiscard;

	}; // End of struct UnsavedChangesOverlayStateParams.

	/*
	* Displays an overlay warning the user for any unsaved changes.
	*/
	class UnsavedChangesOverlayState : public AppState
	{

	private:
		UnsavedChangesOverlayStateParams m_Params;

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

		UnsavedChangesOverlayState(UnsavedChangesOverlayStateParams params);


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

	}; // End of class UnsavedChangesOverlayState.


}; // End of namespace app.