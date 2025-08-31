#pragma once
#include <functional>
#include "types.h"

namespace app
{

	namespace ImGuiEx
	{

		struct CreateProjectOverlayParams
		{

			/*
			* Indicates if we should display the popup.
			*/
			bool openPopup = false;
			/*
			* Maximum allowed length for the project name.
			*/
			uint32 maxNameLength;

			/*
			* Callback function for when the user presses the create button.
			*/
			std::function<void(string)> OnCreate;
			/*
			* Callback function for when the user presses the dismiss button.
			*/
			std::function<void()> OnCancel;

			/*
			* Stores the project name from the user input.
			* Set internally.
			*/
			string _ProjectName;
		};

		/*
		* Construct the GUI for setting the parameters for creating a new project.
		*/
		void CreateProjectOverlayGui(CreateProjectOverlayParams& m_TextboxParams);


	}; // End of namespace ImGuiEx.

}; // End of namespace app.
