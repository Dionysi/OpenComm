#include "InputTextBox.h"
#include <ImGui/imgui_internal.h>
#include "app/utilities/GuiTextRenderingUtils.h"
#include <core/debug/Log.h>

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
				return charStart >= 0 && charEnd >= 0 && charStart != charEnd;
			}

		} params;




		bool InputTextBox(string text, ImVec2 size)
		{
			if (!ImGui::BeginChild("##input_text_box_child_window", size))
			{
				ImGui::EndChild();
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

			drawlist->PushClipRect(wpos, wpos + avail);

			// Add background.
			drawlist->AddRectFilled(wpos, wpos + avail, ImGui::GetColorU32(ImGuiCol_FrameBg), style.FrameRounding);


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
				ImVec2 tsize = ImGui::CalcTextSize(line.c_str(), 0, false, wrapwidth);
				ImRect tbb(tpos, tpos + tsize);

				// Add item to ImGui.
				ImGui::ItemSize(tsize);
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
						current + GetCharacterPosition(text, font, lineheight, fontscale, tbb.Min, io.MousePos, wrapwidth);


					ImGui::MarkItemEdited(lineID);
				}
				else if (held && tbb.Contains(io.MousePos))
				{
					params.charEnd = params.cursorPos =
						current + GetCharacterPosition(text, font, lineheight, fontscale, tbb.Min, io.MousePos, wrapwidth);


					ImGui::MarkItemEdited(lineID);
				}
				else if (released)
				{
					params.selecting = false;
					ImGui::MarkItemEdited(lineID);
				}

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

						drawlist->AddLine(ImVec2(tbb.Min.x + hoffset, tbb.Min.y), ImVec2(tbb.Min.x + hoffset, tbb.Max.y), ImGui::GetColorU32(ImGuiCol_Text));
					}

				} // End of if ImGui::IsWindowFocused().

				// Draw text to screen.
				drawlist->AddText(font, fontsize, tpos, ImGui::GetColorU32(ImGuiCol_Text), line.c_str());

				// Increment the character offset.
				current += line.size();
				voffset += lineheight;
			}

			// Handle user keyboard input.
			if (ImGui::IsWindowFocused())
			{
				bool shift = ImGui::IsKeyDown(ImGuiKey_ModShift);
				bool ctrl = ImGui::IsKeyDown(ImGuiKey_ModCtrl);
				bool left = ImGui::IsKeyPressed(ImGuiKey_LeftArrow, true);
				bool right = ImGui::IsKeyPressed(ImGuiKey_RightArrow, true);

				if (ImGui::IsKeyPressed(ImGuiKey_A) && ctrl)
				{
					params.charStart = 0;
					params.charEnd = text.size();
					params.cursorPos = text.size();
				}

				// Update cursor pos.
				if (left)
				{
					params.cursorPos = ImClamp(params.cursorPos - 1, 0, (int32)text.size());

					// Update selection.
					if (shift)
					{
						if (params.hasSelection())
						{
							params.charEnd = params.cursorPos;
						}
						else
						{
							params.charStart = ImClamp(params.cursorPos + 1, 0, (int32)text.size());
							params.charEnd = params.cursorPos;
						}
					}
					else
					{
						params.charStart = params.charEnd = -1;
					}
				}
				if (right)
				{
					params.cursorPos = ImClamp(params.cursorPos + 1, 0, (int32)text.size());

					// Update selection.
					if (shift)
					{
						if (params.hasSelection())
						{
							params.charEnd = params.cursorPos;
						}
						else
						{
							params.charStart = ImClamp(params.cursorPos - 1, 0, (int32)text.size());
							params.charEnd = params.cursorPos;
						}
					}
					else
					{
						params.charStart = params.charEnd = -1;
					}
				}

			}




			drawlist->PopClipRect();
			ImGui::EndChild();

			return false;
		}

	}; // End of namespace ImGuiEx.

}; // End of namespace app.