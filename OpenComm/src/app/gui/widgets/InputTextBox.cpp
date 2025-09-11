#include "InputTextBox.h"
#include <ImGui/imgui_internal.h>
#include "app/utilities/GuiTextRenderingUtils.h"
#include <core/debug/Log.h>
#include <OpenComm.h>

namespace app
{

	namespace ImGuiEx
	{

		struct ActiveInputTextBoxParams
		{

			/*
			* Indicates if the user is currently selecting.
			*/
			bool selecting;

			/*
			* Index of the character from which the user started dragging.
			*/
			int32 charStart;
			/*
			* Index of the character that the user ended dragging on.
			*/
			int32 charEnd;

			/*
			* Current cursor position.
			*/
			int32 cursorPos;

			void Reset()
			{
				selecting = false;
				charStart = -1;
				charEnd = -1;
				cursorPos = -1;
			}

			bool hasSelection() const
			{
				return charStart >= 0 && charEnd >= 0;//&& charStart != charEnd;
			}

		} params;




		bool InputTextBox(string text, ImVec2 size)
		{

			ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::GetColorU32(ImGuiCol_FrameBg));
			if (!ImGui::BeginChild("##input_text_box_child_window", size))
			{
				ImGui::EndChild();
				ImGui::PopStyleColor();
				return false;
			}


			ImVec2 wpos = ImGui::GetCursorScreenPos();
			ImVec2 avail = ImGui::GetContentRegionAvail();


			ImGuiIO& io = ImGui::GetIO();
			ImGuiStyle& style = ImGui::GetStyle();
			ImDrawList* drawlist = ImGui::GetCurrentWindow()->DrawList;

			// TODO: check if window is appearing.
			ImRect bb(wpos, wpos + avail);
			if (bb.Contains(io.MousePos) && io.MouseClicked[0] && !ImGui::IsAnyItemActive() && !ImGui::IsAnyItemHovered())
			{
				params.Reset();
			}

			//drawlist->PushClipRect(wpos, wpos + avail);

			// Add background.
			//drawlist->AddRectFilled(wpos, wpos + avail, ImGui::GetColorU32(ImGuiCol_FrameBg), style.FrameRounding);


			// Line height. 
			ImFont* font = ImGui::GetIO().Fonts->Fonts[0];
			float32 lineheight = ImGui::GetTextLineHeight();
			float32 fontscale = lineheight / font->FontSize;
			float32 fontsize = ImGui::GetFontSize();
			float32 wrapwidth = avail.x - style.FramePadding.x * 2.0f;

			// Split text into visible lines.
			std::vector<string> visibleLines =
				SplitTextInVisibleLines(text, font, lineheight, fontscale, wrapwidth);

			ImGuiID lineID = ImGui::GetID("##text_box_input_line_id");

			int32 current = 0;
			float32 voffset = 0.0f;

			// Render each of the visible lines and handle user input for them.
			for (const string& line : visibleLines)
			{
				// Add spacing to the widget.
				ImGui::SetCursorPosX(style.FramePadding.x);

				// Add the line's bb.
				ImVec2 tpos = ImGui::GetCursorScreenPos();
				ImVec2 tsize = ImVec2(wrapwidth, lineheight);
				//ImVec2 tsize = ImGui::CalcTextSize(line.c_str(), 0, false, wrapwidth);
				ImRect tbb(tpos, tpos + ImVec2(wrapwidth, lineheight));

				ImGui::ItemSize(tsize);

				// Only draw selection and cursor for active window.
				if (ImGui::IsWindowFocused())
				{

					// Check if has selection.
					if (params.hasSelection())
					{
						int32 cstart = params.charStart < params.charEnd ? params.charStart : params.charEnd;
						int32 cend = params.charStart < params.charEnd ? params.charEnd : params.charStart;

						// Check if the visible line contains any of the selected characters.
						if ((current <= cend) && (cstart <= current + line.size()))
						{
							// Calculate the character offset in the visible line. 
							int32 charOffset = current < cstart ?
								cstart - current :
								0;
							int32 charLimit = current + line.size() > cend ?
								cend - current :
								line.size();

							// Draw the background for the visible line.
							float32 hoffset;
							float32 width = CalcVisibleLineSize(line, font, fontscale, charOffset, charLimit, hoffset);

							ImVec2 bgmin(tbb.Min.x + hoffset, tbb.Min.y);
							ImVec2 bgmax = bgmin + ImVec2(width, lineheight);

							drawlist->AddRectFilled(bgmin, bgmax, ImGui::GetColorU32(ImGuiCol_TextSelectedBg), style.FrameRounding);
						}
					}

					// Draw cursor pos.
					if ((current <= params.cursorPos && current + line.size() > params.cursorPos) ||
						current + line.size() == text.size() && params.cursorPos == text.size())
					{
						float32 hoffset;
						float32 width = CalcVisibleLineSize(line, font, fontscale, params.cursorPos - current, params.cursorPos - current, hoffset);

						drawlist->AddLine(ImVec2(tbb.Min.x + hoffset, tbb.Min.y), ImVec2(tbb.Min.x + hoffset, tbb.Max.y), ImGui::GetColorU32(ImGuiCol_Text), 1.0f * OpenComm::GetWindow().m_ContentScaleX);
					}

				} // End of if ImGui::IsWindowFocused().

				// Draw text to screen.
				drawlist->AddText(font, fontsize, tpos, ImGui::GetColorU32(ImGuiCol_Text), line.c_str());

				// Increment the character offset.
				current += line.size();
				voffset += lineheight;

			} // End of visible line rendering.


			// Handle user text selection using the mouse.
			//ImRect tbb(wpos, wpos + ImVec2(wrapwidth, visibleLines.size() * lineheight));				// This line only uses text bb.
			ImRect tbb = bb;// (wpos, wpos + ImVec2(wrapwidth, visibleLines.size() * lineheight));		// This line uses window bb.
			ImGui::ItemAdd(tbb, lineID);

			// Handle user-interaction for selecting text.
			ImGuiButtonFlags bflags = ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_PressedOnClickReleaseAnywhere;
			bool hovered, held;
			bool released = ImGui::ButtonBehavior(tbb, lineID, &hovered, &held, bflags);

			if (held && !params.selecting)
			{
				params.Reset();

				params.selecting = true;

				params.charStart =
					params.charEnd =
					params.cursorPos =
					GetCharacterPosition(text, font, lineheight, fontscale, tbb.Min, io.MousePos, wrapwidth);


				ImGui::MarkItemEdited(lineID);
			}
			else if (held && tbb.Contains(io.MousePos))
			{
				params.charEnd = params.cursorPos =
					GetCharacterPosition(text, font, lineheight, fontscale, tbb.Min, io.MousePos, wrapwidth);


				ImGui::MarkItemEdited(lineID);
			}
			else if (released)
			{
				params.selecting = false;
				ImGui::MarkItemEdited(lineID);
			}


			// Handle user keyboard input.
			if (ImGui::IsWindowFocused())
			{
				bool left = ImGui::IsKeyPressed(ImGuiKey_LeftArrow, true);
				bool right = ImGui::IsKeyPressed(ImGuiKey_RightArrow, true);
				bool up = ImGui::IsKeyPressed(ImGuiKey_UpArrow, true);
				bool down = ImGui::IsKeyPressed(ImGuiKey_DownArrow, true);

				if (ImGui::IsKeyPressed(ImGuiKey_A) && io.KeyCtrl)
				{
					params.charStart = 0;
					params.charEnd = text.size();
					params.cursorPos = text.size();
				}


				// Store old cursor pos. 
				int32 cposOld = params.cursorPos;
				bool interacted = left || right || up || down;

				// Update cursor pos.
				if (left)
				{
					params.cursorPos = ImMax(params.cursorPos - 1, 0);
				}
				if (right)
				{
					params.cursorPos = ImMin(params.cursorPos + 1, (int32)text.size());
				}
				if (up)
				{
					// Check in which visible line we currently are.
					int32 current = 0;
					int32 lineIndex = 0;
					for (const string& line : visibleLines)
					{
						// We found the current line. 
						if ((cposOld > current && cposOld <= current + line.size()) ||
							cposOld == 0 && lineIndex == 0)
						{
							// Adjust the cursor position according to the current line.
							// We are already at the top of the text, go to the start 
							// of the line.
							if (lineIndex == 0)
							{
								params.cursorPos = 0;
							} 
							else
							{
								// Character offset in current line.
								int32 cOffset = params.cursorPos - current;

								// Check for the character offset in the previous line. 
								const string& linePrev = visibleLines[lineIndex - 1];

								// Calc the line offset in the previous line.
								int32 cOffsetPrev = ImMin(cOffset, (int32)linePrev.size());

								// Calculate the new cursor position in the previous line. 
								params.cursorPos = current - linePrev.size() + cOffsetPrev;
							}

							break;

						} // End of check if cursor pos is in current line.

						lineIndex++;
						current += line.size();
					}

				} // End of up-arrow key handling.
				if (down)
				{
					// Check in which visible line we currently are.
					int32 current = 0;
					int32 lineIndex = 0;
					for (const string& line : visibleLines)
					{
						// We found the current line. 
						if ((cposOld > current && cposOld <= current + line.size()) ||
							cposOld == 0 && lineIndex == 0)
						{
							// Adjust the cursor position according to the current line.
							// We are already at the last visible line. Set cursor to end
							// of the text.
							if (lineIndex == visibleLines.size() - 1)
							{
								params.cursorPos = text.size();
							}
							// Find the character position in the next line.
							else
							{
								// Character offset in current line.
								int32 cOffset = params.cursorPos - current;

								// Check for the character offset in the previous line. 
								const string& lineNext = visibleLines[lineIndex + 1];

								// Calc the line offset in the previous line.
								int32 cOffsetNext = ImMin(cOffset, (int32)lineNext.size());

								// Calculate the new cursor position in the previous line. 
								params.cursorPos = current + line.size() + cOffsetNext;
							}

							break;

						} // End of check if cursor pos is in current line.

						lineIndex++;
						current += line.size();
					}

				} // End of down-arrow key handling.

				// Whenever the user interacted with the arrow keys, update the selection.
				if (interacted)
				{
					// User holds shift, update selection.
					if (io.KeyShift)
					{
						// Always update end of selection to cursor pos.
						params.charEnd = params.cursorPos;
						
						// If no initial selection, set start to previous cursor position.
						if (!params.hasSelection())
						{
							params.charStart = cposOld;
						}
					}
					// User does not hold shift, clear selection.
					else
					{
						params.charStart = params.charEnd = -1;
					}
				}
			}



			//drawlist->PopClipRect();
			ImGui::PopStyleColor();
			ImGui::EndChild();

			return false;
		}

	}; // End of namespace ImGuiEx.

}; // End of namespace app.