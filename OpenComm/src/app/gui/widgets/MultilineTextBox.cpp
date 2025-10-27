#include "MultilineTextBox.h"
#include <ImGui/imgui_internal.h>
#include "app/utilities/GuiTextRenderingUtils.h"

#include "core/debug/Log.h"
#include "core/error/Assert.h"
#include <IconFontCppHeaders/IconsFontAwesome7.h>


namespace app
{

	namespace ImGuiEx
	{
		struct ActiveMultilineTextBoxParams
		{
			ImGuiID activeWidgetID = 0;

			/*
			* Indicates if the user is currently interacting with the selection.
			*/
			bool selecting = false;

			/*
			* Character indices for where the selection starts and ends.
			*/
			int32 charStart = -1, charEnd = -1;
			/*
			* Line indices for the line where the user started selecting, and the line where the user stopped selecting.
			*/
			int32 lineStart = -1, lineEnd = -1;

			/*
			* Blinking timer for the carret.
			*/
			float32 cursorBlinkTimer = 0.0f;

			void reset()
			{
				selecting = false;
				charStart = -1;
				charEnd = -1;
				lineStart = -1;
				lineEnd = -1;
			}

			bool hasSelection()
			{
				return
					charStart >= 0 && charEnd >= 0 &&
					lineStart >= 0 && lineEnd >= 0;
			}

			/*
			* Retrieve the selection indices where ls <= le and cs <= ce when ls == le.
			* @param[out] ls				Index of line where selection starts.
			* @param[out] cs				Index of character in the line where the selection starts.
			* @param[out] le				Index of line where selection ends.
			* @param[out] ce				Index of character in the line where the selection ends.
			*/
			void GetSelection(int32& ls, int32& cs, int32& le, int32& ce)
			{
				// Default, lineStart < lineEnd.
				ls = lineStart, cs = charStart;
				le = lineEnd, ce = charEnd;

				if (lineEnd < lineStart)
				{
					ls = lineEnd, cs = charEnd;
					le = lineStart, ce = charStart;
				}
				else if (lineStart == lineEnd && charStart > charEnd)
				{
					ls = lineStart, cs = charEnd;
					le = lineEnd, ce = charStart;
				}

			}

		} params;


		void MultilineTextBox(std::vector<string> lines, ImVec2 size)
		{

			ImGuiWindow* window = ImGui::GetCurrentWindow();
			if (window->SkipItems) return;

			ImGuiID wid = ImGui::GetID("##multi_text_box_child_window");

			//ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::GetColorU32(ImGuiCol_FrameBg));
			if (!ImGui::BeginChild(wid, size))
			{
				ImGui::EndChild();
				//ImGui::PopStyleColor();
				return;
			}

			ImVec2 wpos = ImGui::GetCursorScreenPos();
			ImVec2 avail = ImGui::GetContentRegionAvail();
			ImRect bb(wpos, wpos + avail);

			ImGuiIO& io = ImGui::GetIO();
			ImGuiStyle& style = ImGui::GetStyle();
			ImDrawList* drawlist = ImGui::GetCurrentWindow()->DrawList;

			ImGui::Dummy(style.FramePadding);

			// Check if window just dissappeared.
			if (!ImGui::IsWindowFocused() && params.activeWidgetID == wid)
			{
				params.activeWidgetID = 0;
				params.reset();
			}

			// Check if window is appearing.
			if ((ImGui::IsWindowFocused() || ImGui::IsWindowAppearing()) && params.activeWidgetID == 0)
			{
				params.activeWidgetID = wid;
				params.reset();
			}

			// Claim input.
			if (ImGui::IsWindowFocused())
			{
				io.WantCaptureKeyboard = true;
			}

			// Line height. 
			ImFont* font = ImGui::GetIO().Fonts->Fonts[0];
			float32 lineheight = ImGui::GetTextLineHeight();
			float32 fontscale = lineheight / ImGui::GetFontSize(); // font->FontSize;
			float32 fontsize = ImGui::GetFontSize();
			float32 wrapwidth = avail.x - style.FramePadding.x * 2.0f;

			// Selection rendering values.
			bool hasSelection = params.hasSelection();

			int32 lineStart, lineEnd;
			int32 charStart, charEnd;
			params.GetSelection(lineStart, charStart, lineEnd, charEnd);


			// Used for text selection.
			int32 currentLineIndex = 0;

			// Render each input line.
			for (const string& input : lines)
			{

				int32 currentCharacter = 0;

				// Split line into visible lines.
				std::vector<string> visible = SplitTextInVisibleLines(input, font, fontsize, wrapwidth);

				// Render visible lines.
				for (const string& line : visible)
				{
					// Add spacing to the widget.
					ImGui::SetCursorPosX(style.FramePadding.x);

					// Add the line's bb.
					ImVec2 tpos = ImGui::GetCursorScreenPos();
					ImVec2 tsize = ImVec2(wrapwidth, lineheight);

					ImRect tbb(tpos, tpos + ImVec2(ImGui::CalcTextSize(line.c_str()).x, lineheight));     // Tight bounding box.
					ImRect fbb(tpos, tpos + tsize);	                                                      // Full bounding box.

					// Register bb to ImGui.
					ImGui::ItemSize(tsize);

					// Check for user interaction and highlight selection.
					if (ImGui::IsWindowFocused())
					{
						/* USER INTERACTION. */

					   // User start selecting by clicking exactly on the text.
						if (!params.selecting && tbb.Contains(io.MousePos) && io.MouseDown[0])
						{
							// Reset current selection.
							params.reset();

							// Update parameters.
							params.selecting = true;

							// Set selected line.
							params.lineStart = currentLineIndex;
							params.lineEnd = currentLineIndex;

							// Calculate selected character.
							params.charStart = params.charEnd =
								currentCharacter + GetCharacterPosition(line, font, lineheight, fontsize, fontscale, tbb.Min, io.MousePos, wrapwidth);
						}

						// User continues selecting by holding mouse down anywhere on text line.
						else if (params.selecting && fbb.Contains(io.MousePos) && io.MouseDown[0])
						{
							params.lineEnd = currentLineIndex;
							params.charEnd = currentCharacter +
								GetCharacterPosition(line, font, lineheight, fontsize, fontscale, tbb.Min, io.MousePos, wrapwidth);
						}


						/* HIGHLIGHT SELECTION */

						if (hasSelection)
						{
							// Check if line is part of the selection.
							if (lineStart <= currentLineIndex && currentLineIndex <= lineEnd)
							{
								// Get the start and end character for the highlight.
								int32 length = line.size();
								int32 c0 = (currentLineIndex == lineStart && currentCharacter < charStart) ? ImMax(charStart - currentCharacter, 0) : 0;
								int32 c1 = (currentLineIndex == lineEnd && currentCharacter + length > charEnd) ? ImMin(charEnd - currentCharacter, length) : length;

								// Only draw the background whenever there is anything to draw.
								if (c0 < c1)
								{
									// Draw the background for the visible line.
									float32 hoffset;
									float32 width = CalcVisibleLineSize(line, font, fontscale, c0, c1, hoffset);

									ImVec2 bgmin(tbb.Min.x + hoffset, tbb.Min.y);
									ImVec2 bgmax = bgmin + ImVec2(width, lineheight);

									drawlist->AddRectFilled(bgmin, bgmax, ImGui::GetColorU32(ImGuiCol_TextSelectedBg), style.FrameRounding);
								}
							}
						}

					} // End of highlighting selection.


					// Draw text to screen.
					drawlist->AddText(font, fontsize, tpos, ImGui::GetColorU32(ImGuiCol_Text), line.c_str());

					// Increment the character offset.
					currentCharacter += line.size();

				} // End of rendering visible lines.


				// Increment line index.
				currentLineIndex++;

			} // End of rendering input lines.

			// User finishes selecting text.
			if (params.selecting && io.MouseClicked[0])
			{
				params.selecting = false;
			}

			// Deselect text.
			if ((!params.selecting && bb.Contains(io.MousePos) && io.MouseClicked[0]) ||
				ImGui::IsKeyReleased(ImGuiKey_Escape))
			{
				params.reset();
			}


			if (ImGui::IsWindowFocused())
			{
				// Select all.
				bool ctrl = ImGui::IsKeyDown(ImGuiKey_ModCtrl);
				if (ImGui::IsKeyReleased(ImGuiKey_A) && ctrl)
				{
					params.lineStart = 0;
					params.lineEnd = lines.size() - 1;

					params.charStart = 0;
					params.charEnd = lines.back().size();
				}

				// Copy.
				if (ImGui::IsKeyReleased(ImGuiKey_C) && ctrl)
				{
					CopySelectionToClipboard(lines, lineStart, charStart, lineEnd, charEnd);
					params.reset();
				}
			}

			//ImGui::PopStyleColor();
			ImGui::EndChild();
		}



	}; // End of namespace ImGuiEx.


}; // End of namespace app.