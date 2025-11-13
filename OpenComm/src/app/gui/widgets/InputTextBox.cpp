#include "InputTextBox.h"
#include "OpenComm.h"
#include "core/debug/Log.h"
#include "app/utilities/GuiTextRenderingUtils.h"
#include <map>
#include <ImGui/imgui_internal.h>

namespace app
{

	namespace ImGuiEx
	{

		struct ActiveInputTextBoxParams
		{

			/*
			* Indicates if the user is currently selecting.
			*/
			bool selecting = false;

			/*
			* Index of the character from which the user started dragging.
			*/
			int32 charStart = -1;
			/*
			* Index of the character that the user ended dragging on.
			*/
			int32 charEnd = -1;

			/*
			* Current cursor position.
			*/
			int32 cursorPos = 0;

			/*
			* Stores the text for the InputTextBox whenever it becomes active.
			* This container is then used for editing the text. When the widget
			* is not active, the container from the parameters is used for
			* displaying the text.
			*/
			string text;

			/*
			* Blinking timer for the carret.
			*/
			float32 cursorBlinkTimer = 0.0f;

			/*
			* Stores the currently active widget id.
			*/
			ImGuiID activeWidgetID = 0;

			/*
			* Previous maximum scroll y value.
			*/
			float32 pScrollMax = 0.0f;
			/*
			* Previous current scroll value.
			*/
			float32 pScrollCur = 0.0f;

			void Reset()
			{
				selecting = false;
				charStart = -1;
				charEnd = -1;
				cursorPos = 0;
				cursorBlinkTimer = 0.0f;
				pScrollMax = ImGui::GetScrollMaxY();
				pScrollCur = ImGui::GetScrollY();
			}

			bool hasSelection() const
			{
				return charStart >= 0 && charEnd >= 0 && charStart != charEnd;
			}

		} params;

		void ClearSelection(string& container)
		{
			if (params.hasSelection())
			{
				// Retrieve the text from the string.
				int32 cstart = ImMin(params.charStart, params.charEnd);
				int32 cend = ImMax(params.charStart, params.charEnd);

				// Update string.
				container.erase(cstart, (cend - cstart));

				// Update cursor position.
				params.cursorPos = cstart;

				// Clear selection.
				params.charStart = params.charEnd = -1;
			}

		}

		/*
		* Inserts text into the container string at the cursor position.
		* If the user has currently selected text, the selected text is
		* first deleted.
		*/
		void InsertText(string& container, const string& text)
		{
			// Clear selection first.
			ClearSelection(container);

			// Do not insert empty text.
			if (text.empty()) return;
			if (text[0] == '\0') return;

			// Insert text.
			container.insert(params.cursorPos, text);
			params.cursorPos += text.size();

		}

		bool HandleTyping(string& container)
		{
			ImGuiIO& io = ImGui::GetIO();
			bool input = false;

			if (io.InputQueueCharacters.size() == 0)
			{
				return input;
			}

			// Text input for unicode codepoints.
			for (int32 n = 0; n < io.InputQueueCharacters.size(); n++)
			{
				ImWchar c = io.InputQueueCharacters[n];
				if (c == 0) continue;

				// Ignore control characters (handle newline separately).
				if (c < 32)
				{
					continue;
				}

				// Convert code point to character. 
				char buffer[5];
				int32 len = ImTextCharToUtf8(buffer, c);
				string utf8c = string(buffer, len);

				// Insert in string.
				InsertText(container, utf8c);

				input = true;
			}

			// Consume input.
			io.InputQueueCharacters.resize(0);

			return input;
		}

		bool HandleTextEditing(string& container)
		{
			ImGuiIO& io = ImGui::GetIO();

			bool input = false;

			// Handle newline.
			if (io.KeyShift && ImGui::IsKeyPressed(ImGuiKey_Enter, true))
			{
				InsertText(container, string("\n"));
				input = true;
			}

			// Handle backspace.
			if (ImGui::IsKeyPressed(ImGuiKey_Backspace, true))
			{
				if (params.hasSelection())
				{
					// Erase selection.
					ClearSelection(container);
				}
				else if (params.cursorPos > 0)
				{
					container.erase(params.cursorPos - 1, 1);
					params.cursorPos--;
				}
				input = true;
			}

			// Handle delete.
			if (ImGui::IsKeyPressed(ImGuiKey_Delete, true) && params.cursorPos < container.size())
			{
				if (params.hasSelection())
				{
					ClearSelection(container);
				}
				else
				{
					container.erase(params.cursorPos, 1);
				}
				input = true;
			}

			// Handle text cutting.
			if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_X))
			{
				if (params.hasSelection())
				{
					// Retrieve the text from the string.
					int32 cstart = ImMin(params.charStart, params.charEnd);
					int32 cend = ImMax(params.charStart, params.charEnd);

					// Copy selection to clipboard. 
					string substr = container.substr(cstart, (cend - cstart) + 1);
					ImGui::SetClipboardText(substr.c_str());

					// Clear the selection.
					ClearSelection(container);

					// Clear selection.
					params.charStart = params.charEnd = -1;

					input = true;
				}
			}

			// Handle text pasting.
			if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_V))
			{
				if (const char* clip = ImGui::GetClipboardText())
				{
					InsertText(container, string(clip));
					input = true;
				}
			}

			input = input || HandleTyping(container);

			return input;
		}


		void HandleTextSelection(const string& text, const std::vector<string>& visibleLines)
		{
			ImGuiIO& io = ImGui::GetIO();

			bool left = ImGui::IsKeyPressed(ImGuiKey_LeftArrow, true);
			bool right = ImGui::IsKeyPressed(ImGuiKey_RightArrow, true);
			bool up = ImGui::IsKeyPressed(ImGuiKey_UpArrow, true);
			bool down = ImGui::IsKeyPressed(ImGuiKey_DownArrow, true);

			bool home = ImGui::IsKeyPressed(ImGuiKey_Home);
			bool end = ImGui::IsKeyPressed(ImGuiKey_End);

			// Store old cursor pos. 
			int32 cposOld = params.cursorPos;
			bool arrowInteraction = left || right || up || down || home || end;


			if (ImGui::IsKeyPressed(ImGuiKey_C) && io.KeyCtrl)
			{
				// Retrieve the text from the string.
				int32 cstart = ImMin(params.charStart, params.charEnd);
				int32 cend = ImMax(params.charStart, params.charEnd);

				// Copy selection to clipboard. 
				string substr = text.substr(cstart, (cend - cstart) + 1);
				ImGui::SetClipboardText(substr.c_str());
			}

			if (ImGui::IsKeyPressed(ImGuiKey_A) && io.KeyCtrl)
			{
				params.charStart = 0;
				params.charEnd = text.size();
				params.cursorPos = text.size();
			}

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
							int32 cOffsetPrev = ImMin(cOffset, (int32)linePrev.size() - 1);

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
							int32 cOffsetNext = ImMin(cOffset, (int32)lineNext.size() - 1);

							if (lineIndex + 1 == visibleLines.size() - 1)
							{
								cOffsetNext += 1;
							}

							// Calculate the new cursor position in the previous line. 
							params.cursorPos = current + line.size() + cOffsetNext;
						}

						break;

					} // End of check if cursor pos is in current line.

					lineIndex++;
					current += line.size();
				}

			} // End of down-arrow key handling.
			if (home)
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
						// Adjust the cursor position to the start of the current line.
						params.cursorPos = current;
						break;

					} // End of check if cursor pos is in current line.

					lineIndex++;
					current += line.size();
				}
			}
			if (end)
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
						// Adjust the cursor position to the start of the current line.
						if (lineIndex == visibleLines.size() - 1)
						{
							params.cursorPos = current + line.size();
						}
						else
						{
							params.cursorPos = current + line.size() - 1;
						}
						break;

					} // End of check if cursor pos is in current line.

					lineIndex++;
					current += line.size();
				}
			}

			// Whenever the user interacted with the arrow keys, update the selection.
			if (arrowInteraction)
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

			// Escape clears selection.
			if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
			{
				params.charStart = params.charEnd = -1;
			}

		}


		bool InputTextBox(string& _text, ImVec2 size, bool readOnly, bool trueOnType, ImGuiCol backgroundCol)
		{

			ImGuiWindow* window = ImGui::GetCurrentWindow();
			if (window->SkipItems) return false;

			ImGuiID wid = ImGui::GetID("##input_text_box_child_window");
			ImGuiIO& io = ImGui::GetIO();
			ImGuiStyle& style = ImGui::GetStyle();

			ImFont* font = ImGui::GetIO().Fonts->Fonts[0];
			float32 lineheight = ImGui::GetTextLineHeight();
			float32 fontscale = lineheight / ImGui::GetFontSize();
			float32 fontsize = ImGui::GetFontSize();

			// Wrap around text if no size passed.
			float32 width = size.x == 0.0f ? ImGui::GetContentRegionAvail().x : size.x;
			float32 height = size.y;
			if (height == 0)
			{
				float32 nbLines = (float32)SplitTextInVisibleLines(_text, font, fontsize, width - style.FramePadding.x * 2.0f).size();
				height = nbLines * (lineheight + style.FramePadding.y + 1.0f /* Apparantly there is one pixel offset per line being drawn. */)
					+ style.WindowPadding.y * 1.0f;
			}


			ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::GetColorU32(backgroundCol));
			if (!ImGui::BeginChild(wid, ImVec2(width, height)))
			{
				ImGui::EndChild();
				ImGui::PopStyleColor();
				return false;
			}
			
			if (ImGui::IsWindowHovered())
			{
				ImGui::SetMouseCursor(ImGuiMouseCursor_TextInput);
			}

			// Check if the scroll bar is currently active:
			ImGuiID scrollID = ImGui::GetWindowScrollbarID(ImGui::GetCurrentWindow(), ImGuiAxis_Y);
			bool scrollActive = (ImGui::GetActiveID() == scrollID) && (scrollID != 0);

			ImVec2 wpos = ImGui::GetCursorScreenPos();
			ImVec2 avail = ImGui::GetContentRegionAvail();
			ImRect bb(wpos, wpos + avail);

			ImDrawList* drawlist = ImGui::GetCurrentWindow()->DrawList;

			ImGui::Dummy(style.FramePadding);


			bool edited = false;

			// Check if window just dissappeared.
			if (!ImGui::IsWindowFocused() && params.activeWidgetID == wid)
			{
				//// If text was edited and users deactivates the widget by clicking another window,
				//// we process the text changes for the user.
				//if (params.text != _text)
				//{
				//	edited = true;
				//	_text = params.text;
				//}

				params.text.clear();
				params.activeWidgetID = 0;
				params.Reset();
			}

			// Check if window is appearing.
			if ((ImGui::IsWindowFocused() || ImGui::IsWindowAppearing()) && params.activeWidgetID == 0)
			{
				params.text.clear();
				params.activeWidgetID = wid;
				params.Reset();
				params.text = _text;
			}

			// Claim input.
			if (ImGui::IsWindowFocused())
			{
				io.WantCaptureKeyboard = true;
			}

			// Use the correct container.
			string& text = (ImGui::IsWindowFocused() && !readOnly) ? params.text : _text;

			// Line height. 
			float32 wrapwidth = avail.x - style.FramePadding.x * 2.0f;

			// Split text into visible lines.
			std::vector<string> visibleLines = SplitTextInVisibleLines(text, font, fontsize, wrapwidth);

			ImGuiID lineID = ImGui::GetID("##text_box_input_line_id");

			int32 current = 0;
			float32 voffset = 0.0f;

			// Render each of the visible lines and handle user input for them.
			for (const string& line : visibleLines)
			{
				// Add spacing to the widget.
				ImGui::Dummy(ImVec2(style.FramePadding.x, 0.0f));
				ImGui::SameLine();

				// Add the line's bb.
				ImVec2 tpos = ImGui::GetCursorScreenPos();
				ImVec2 tsize = ImVec2(wrapwidth, lineheight);

				float32 twidth = ImGui::CalcTextSize(line.c_str()).x;
				ImRect tbb(tpos, tpos + ImVec2(wrapwidth, lineheight));

				ImGui::ItemSize(tsize);

				// Only draw selection and cursor for active window.
				if (ImGui::IsWindowFocused())
				{

					// Check if has selection.
					if (params.hasSelection() && (params.charEnd - params.charStart) != 0)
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
					if (!readOnly)
					{
						if ((current <= params.cursorPos && current + line.size() > params.cursorPos) ||
							current + line.size() == text.size() && params.cursorPos == text.size())
						{
							float32 hoffset;
							float32 width = CalcVisibleLineSize(line, font, fontscale, params.cursorPos - current, params.cursorPos - current, hoffset);

							// Add cursor blinking.
							params.cursorBlinkTimer += io.DeltaTime;
							params.cursorBlinkTimer = fmod(params.cursorBlinkTimer, 1.00f);

							// Only draw cursor half the time.
							if (params.cursorBlinkTimer < 0.500f)
								drawlist->AddLine(ImVec2(tbb.Min.x + hoffset, tbb.Min.y), ImVec2(tbb.Min.x + hoffset, tbb.Max.y), ImGui::GetColorU32(ImGuiCol_Text), 1.0f * OpenComm::Window().m_ContentScaleX);
						}
					}

				} // End of if ImGui::IsWindowFocused().

				// Handle selection.
				if (tbb.Contains(io.MousePos) && ImGui::IsWindowFocused() && !scrollActive)
				{
					bool held = io.MouseDown[0];

					if (held && !params.selecting)
					{
						params.Reset();
						params.selecting = true;

						params.charStart =
							params.charEnd =
							params.cursorPos =
							current + GetCharacterPosition(line, font, lineheight, fontsize, fontscale, tbb.Min, io.MousePos, wrapwidth);
						ImGui::MarkItemEdited(lineID);
						ImGui::SetActiveID(wid, ImGui::GetCurrentWindow());
					}
					else if (held)
					{
						params.charEnd = params.cursorPos =
							current + GetCharacterPosition(line, font, lineheight, fontsize, fontscale, tbb.Min, io.MousePos, wrapwidth);
						ImGui::MarkItemEdited(lineID);
					}
				}

				// Draw text to screen.
				drawlist->AddText(font, fontsize, tpos, ImGui::GetColorU32(ImGuiCol_Text), line.c_str());

				// Increment the character offset.
				current += line.size();
				voffset += lineheight + style.FramePadding.y;

			} // End of visible line rendering.

			// Handle text selection finished.
			if (params.selecting && ImGui::IsWindowFocused() && !io.MouseDown[0])
			{
				params.selecting = false;
				ImGui::MarkItemEdited(lineID);
				ImGui::SetActiveID(0, ImGui::GetCurrentWindow());
			}


			// Handle user keyboard input.
			if (!ImGui::IsWindowFocused())
			{
				ImGui::PopStyleColor();
				ImGui::EndChild();

				return edited;
			}

			// Handle text selection via arrow keys.
			HandleTextSelection(text, visibleLines);

			// Only handle text editing when not read only.
			if (!readOnly)
			{
				// Handle text editing.
				if (HandleTextEditing(text))
				{
					// Clear selection.
					params.charStart = params.charEnd = -1;
					ImGui::MarkItemEdited(wid);

					if (trueOnType)
					{
						edited = true;
						_text = params.text;
					}
				}

				if (!trueOnType && !ImGui::IsKeyDown(ImGuiKey_ModCtrl) && !ImGui::IsKeyDown(ImGuiKey_ModShift) && ImGui::IsKeyPressed(ImGuiKey_Enter) && params.text != _text)
				{
					edited = true;
					_text = params.text;
					ImGui::FocusWindow(nullptr);
				}
			}


			// Auto scroll to end.
			float32 scrollCur = ImGui::GetScrollY();
			float32 scrollMax = ImGui::GetScrollMaxY();

			if (!scrollActive)
			{
				if ((params.pScrollMax - params.pScrollCur) <= (lineheight + style.FramePadding.y * 2.0f) &&
					//(scrollMax - scrollCur) <= (lineheight + style.FramePadding.y * 2.0f) &&
					params.pScrollMax < scrollMax)
				{
					ImGui::SetScrollY(scrollMax);
				}
			}

			params.pScrollCur = scrollCur;
			params.pScrollMax = scrollMax;



			ImGui::PopStyleColor();
			ImGui::EndChild();

			return edited;
		}

	}; // End of namespace ImGuiEx.

}; // End of namespace app.