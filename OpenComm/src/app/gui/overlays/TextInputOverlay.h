#pragma once
#include "types.h"
#include <functional>

namespace app
{

	namespace ImGuiEx
	{
		struct InputTextOverlayParams
		{
			/*
			* Initial text to display.
			*/
			const string text;
			/*
			* Maximum buffer input length.
			*/
			const uint32 maxInputLength;

			/*
			* Label for the input text field.
			*/
			const string inputTextLabel;

			/*
			* Callback function for when the user presses the OK button.
			* @param[in] string				Input text.
			*/
			std::function<void(string)> onOK;
			/*
			* Callback function for when the user pressed the cancel button.
			*/
			std::function<void()> onCancel;
		};

		/*
		* Constructs an overlay window for inputting text with an OK and Cancel button.
		*/
		void InputTextOverlay(string title, const InputTextOverlayParams& params);


	}; // End of namespace ImGuiEx.

}; // End of namespace app.