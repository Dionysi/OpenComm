#pragma once
#include "types.h"
#include <vector>

namespace app
{

	namespace ImGuiEx
	{
		/*
		* Parameters for the textbox.
		*/
		struct TextBoxParams
		{
			/*
			* Textbox window title.
			*/
			string title;
			/*
			* Indicates if the window is currently open.
			*/
			bool open;

			/*
			* Horizontal scroll offset. Maintained internally.
			*/
			float32 _offset;
			/*
			* Scrollbar size, managed internally.
			*/
			float32 _barsize;

			struct
			{
				bool selecting = false;

				/*
				* Index of the line that the user started selecting from.
				*/
				int32 lineStart = -1;
				/*
				* Index of the character from which the user started dragging.
				*/
				int32 charStart= -1;

				/*
				* Index of the line that the user ended dragging on.
				*/
				int32 lineEnd = -1;
				/*
				* Index of the character that the user ended dragging on.
				*/
				int32 charEnd = -1;

				void reset()
				{
					lineStart = -1;
					charStart = -1;
					lineEnd = -1;
					charEnd = -1;

					selecting = false;
				}

				bool has() const
				{
					return lineStart >= 0 && lineEnd >= 0 && charStart >= 0 && charEnd >= 0;
				}

			} _selection;
		};
		
		/*
		* Construct a textbox for displaying multiple messages 
		* similar to a terminal or Windows console.
		* @param[in] lines				Lines to display to the screen.
		* @param[in, out] params		Parameters for constructing the textbox gui.		
		*/
		void TextBox(const std::vector<string>& lines, TextBoxParams& params);

	}; // End of namespace ImGUiEx.

}; // End of namespace app.
