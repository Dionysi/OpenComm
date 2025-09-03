#include "TextBox.h"
#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>
#include "OpenComm.h"
#include "core/debug/Log.h"
#include "app/utilities/StringUtils.h"
#include <IconFontCppHeaders/IconsFontAwesome7.h>

namespace app
{

	namespace ImGuiEx
	{
		constexpr float32 barwidth = 10.0f;

		/*
		* Retrieve the linewidth for string. Does not account for word wrapping.
		* @param[in] line						Input string.
		* @param[in] font						Font used for rendering the string.
		* @param[in] fontscale					Font rendering scale.
		* @param[in] cstart						Character offset.
		* @param[in] cend						Character limit.
		* @param[out] offset					Offset where the line "starts".
		* @returns								Visible line width in pixels.
		*/
		float32 CalcVisibleLineSize(const string& line, ImFont* font, float32 fontscale, int32 cstart, int32 cend, float32& offset)
		{
			const char* begin = line.data();
			const char* end = begin + ImMin(line.size(), (uint64)cend);
			const char* current = begin;


			// Line width.
			float32 width = 0.0f;
			// Set line offset initially to 0.
			offset = 0.0f;

			// Current character position.
			uint32 cp = 0;
			while (current < end)
			{
				// Retrieve code-point for next character.
				int32 adv = ImTextCharFromUtf8(&cp, current, end);

				if (adv == 0)
				{
					// Note to self: this may be erroneous. 
					// If this function fails and debugging
					// does not lead to any clear errors,
					// try replacing this if-body with a
					// break rather than continue.
					current++;
					continue;
				}

				// Retrieve the corresponding glyph for the font. 
				const ImFontGlyph* g = font->FindGlyph(cp);
				float32 a = (g ? g->AdvanceX : font->GetCharAdvance('?')) * fontscale;

				// Increment offset or width based on whether we passed the starting character.
				int32(current - begin) < cstart ? offset += a : width += a;

				// Advance to the next glyph.
				current++;
			}


			return width;
		}
		/*
		* Simple text-splitting function into visible lines. Splits based on
		* newline characters ('\n') and based on the wrap width using ImGui's
		* ImFont::CalcWordWrapPositionA function.
		* @param[in] text				The text to split into visible lines.
		* @param[in] wrapwidth			Text wrapping width. Ignored if 0.
		*/
		std::vector<string> SplitTextInVisibleLines(const string& text, ImFont* font, float32 lineheight, float32 fontscale, float32 wrapwidth)
		{

			std::vector<string> splits = StringUtils::SplitString(text, string("\n"), true);

			// Go over each of the splits and separate them into visible lines based 
			// on ImGui's Font::CalcWordWrapPositionA function.
			std::vector<string> lines;

			for (const string& split : splits)
			{
				const char* begin = split.data();
				const char* end = begin + split.size();
				const char* current = begin;

				// Empty line, add to list.
				if (current == end)
				{
					lines.push_back(string(current, end));
				}

				while (current < end)
				{
					// Find wrapping position.
					const char* lend = font->CalcWordWrapPositionA(fontscale, current, end, wrapwidth);

					// For very small lines.
					if (lend == current)
					{
						lend++;
					}

					// Advance to the next visible line.
					while (lend < end && (*lend == ' ' || *lend == '\n' || *lend == '\r'))
					{
						lend++;
					}

					// Add line to the 
					lines.push_back(string(current, lend));

					// Go to next line.
					current = lend;
				}
			}

			return lines;
		}
		/*
		* Calculate the position of the selected character in the string.
		* This function assumes that we render the text with the default
		* font and font scale.
		* @param[in] text				Text being hovered.
		* @param[in] pos				Text rendering position.
		* @param[in] mouse				Cursor position.
		* @param[in] wrapwidth			Text wrap width. If set to 0 assumes no wrap width.
		* @returns						The index of the character that the user is currently hovering over.
		*								Returns text.size() whenever out of bounds.
		*/
		int32 GetCharacterPosition(const string& text, ImFont* font, float32 lineheight, float32 fontscale, ImVec2 pos, ImVec2 mouse, float32 wrapwidth)
		{
			// Split the text into visible lines.
			std::vector<string> lines = SplitTextInVisibleLines(text, font, lineheight, fontscale, wrapwidth);

			// Calculate the - visible - line that the cursor is currently on.
			int32 lineIndex = int32((mouse.y - pos.y) / lineheight);

			// Invalid line.
			if (lineIndex < 0 || lineIndex >= lines.size()) return text.size();

			// Accumulate nb characters up until the current line index.
			int32 cidx = 0;

			// Note to self: I feel that this will likely cause an error. 
			// Whenever we are copy-pasting text, we should also copy-paste 
			// the newline symbols. However, that is currently not the case.
			// We must test to see how this actually behaves. 
			for (uint32 i = 0; i < lineIndex; i++)
			{
				// Add the number of characters to the line.
				cidx += lines[i].size();
			}

			// Find the position in the line of interest.
			uint32 cp = 0;
			// Stores the glyph-advances.
			float32 dx = 0.0f;

			const char* begin = lines[lineIndex].data();
			const char* end = begin + lines[lineIndex].size();
			const char* current = begin;

			while (current < end)
			{
				// Retrieve code-point for next character.
				int32 adv = ImTextCharFromUtf8(&cp, current, end);

				if (adv == 0)
				{
					// Note to self: this may be erroneous. 
					// If this function fails and debugging
					// does not lead to any clear errors,
					// try replacing this if-body with a
					// break rather than continue.
					current++;
					continue;
				}

				// Retrieve the corresponding glyph for the font. 
				const ImFontGlyph* g = font->FindGlyph(cp);
				float32 a = (g ? g->AdvanceX : font->GetCharAdvance('?')) * fontscale;

				// Check if we found the correct character.
				if (pos.x + dx + a * 0.5f >= mouse.x)
				{
					break;
				}

				// Advance to the next glyph.
				dx += a;
				current++;
			}

			// Return the final position.
			return int32(cidx + (current - begin));
		}
		/*
		* Copies the selected lines to the device clipboard.
		*/
		void CopySelectionToClipboard(const std::vector<string>& lines, const TextBoxParams& params)
		{
			// Check if any selected text.
			if (!params._selection.has())
			{
				return;
			}


			// Fix indices.
			int32 lstart = params._selection.lineStart, lend = params._selection.lineEnd;
			int32 cstart = params._selection.charStart, cend = params._selection.charEnd;

			// Swap whenever start and end are switched.
			if (lstart > lend)
			{
				std::swap(lstart, lend);
				std::swap(cstart, cend);
			}
			// Swap character indices based on size whenever 
			// only a single line is selected.
			else if (lstart == lend && cstart > cend)
			{
				std::swap(cstart, cend);
			}


			// Accumulate text.
			string selection;

			for (int32 i = lstart; i <= lend; i++)
			{
				const string& line = lines[i];

				int32 start = i == lstart ? cstart : 0;
				int32 end = i == lend ? cend : line.size();

				// Add to selection.
				selection += string(line.c_str() + start, line.c_str() + end) + string("\n");
			}

			// Copy to clipboard.
			ImGui::SetClipboardText(selection.c_str());
		}


		void VerticalScrollBarEx(TextBoxParams& params, float32 msgTotalHeight, ImRect bb)
		{
			// Compute scrollbar size based on the content size.
			if (msgTotalHeight < bb.GetHeight())
			{
				params._barsize = bb.GetHeight();
			}
			else
			{
				// Check if the scrollbar was previously scrolled to the end (add small delta).
				const float32 delta = 2.0f;
				bool atEnd =
					ImAbs(bb.GetHeight() - (params._barsize + params._offset)) < delta;

				params._barsize = ImMax(bb.GetHeight() * (bb.GetHeight() / msgTotalHeight), 15.0f * OpenComm::GetWindow().m_ContentScaleY);

				// Bar was at the end, maintain position.
				if (atEnd)
				{
					params._offset = bb.GetHeight() - params._barsize;
				}
			}

			// Clamp offset between allowed values.
			params._offset = ImClamp(params._offset, 0.0f, bb.GetHeight() - params._barsize);

			// Register item with ImGui for user interaction.
			ImGuiID id = ImGui::GetID("##textbox_bar");
			if (!ImGui::ItemAdd(bb, id))
			{
				return;
			}


			// Scrollbar handle.
			ImRect bbHandle(ImVec2(bb.Min.x, bb.Min.y + params._offset), ImVec2(bb.Max.x, bb.Min.y + params._offset + params._barsize));

			// Register item with ImGui for user interaction.
			ImGuiID handleid = ImGui::GetID("##textbox_bar_handle");
			if (!ImGui::ItemAdd(bbHandle, id))
			{
				return;
			}


			// Handle user input. 
			ImGuiButtonFlags flags = ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_PressedOnClickRelease;
			bool hovered, held;
			bool pressed = ImGui::ButtonBehavior(bb, id, &hovered, &held, flags);

			bool handleHovered, handleHeld;
			bool handlePressed = ImGui::ButtonBehavior(bbHandle, id, &handleHovered, &handleHeld, flags);

			if (held || handleHeld)
			{
				params._offset = ImClamp(params._offset + ImGui::GetIO().MouseDelta.y, 0.0f, bb.GetHeight() - params._barsize);
				//ImGui::MarkItemEdited(id);
				ImGui::SetActiveID(id, ImGui::GetCurrentWindow());
			}

			// Draw the scrollbar.
			ImGuiStyle& style = ImGui::GetStyle();
			ImDrawList* drawlist = ImGui::GetCurrentWindow()->DrawList;

			ImU32 barcolor = (hovered || handleHovered) ? ImGui::GetColorU32(ImGuiCol_ScrollbarGrabHovered) :
				(held || handleHeld) ? ImGui::GetColorU32(ImGuiCol_ScrollbarGrabActive) :
				ImGui::GetColorU32(ImGuiCol_ScrollbarGrab);

			drawlist->AddRectFilled(bb.Min, bb.Max, ImGui::GetColorU32(ImGuiCol_ScrollbarBg), style.FrameRounding);
			drawlist->AddRectFilled(bbHandle.Min, bbHandle.Max, barcolor, style.FrameRounding);

		}

		void TextBoxEx(const std::vector<string>& lines, TextBoxParams& params, float32 msgTotalHeight, ImRect bb)
		{

			ImGuiIO& io = ImGui::GetIO();
			ImGuiStyle& style = ImGui::GetStyle();
			ImDrawList* drawlist = ImGui::GetCurrentWindow()->DrawList;


			// Line height. 
			ImFont* font = ImGui::GetIO().Fonts->Fonts[0];
			float32 lineheight = ImGui::GetTextLineHeight();
			float32 fontscale = lineheight / font->FontSize;
			float32 fontsize = ImGui::GetFontSize();

			ImGuiID id = ImGui::GetID("##text_box_content");
			ImGui::ItemAdd(bb, id);

			drawlist->PushClipRect(bb.Min, bb.Max);

			// Visible text region.
			float32 ymin = (msgTotalHeight / bb.GetHeight()) * params._offset;
			float32 ymax = ymin + (msgTotalHeight / bb.GetHeight()) * params._barsize;

			// Draw the lines to the screen. 
			float32 offset = 0.0f;
			float32 wrapWidth = bb.GetWidth();// -style.FramePadding.x * 2.0f;


			ImGuiID lineID = ImGui::GetID("##text_box_line_id");

			for (uint32 i = 0; i < lines.size(); i++)
			{
				const string& line = lines[i];

				// Out of visible range, future lines also not visible. 
				if (offset > ymax) break;

				// Calculate text size.
				float32 textheight = ImGui::CalcTextSize(line.c_str(), nullptr, false, wrapWidth).y;

				// Out of visible range, go to next.
				if (offset + textheight < ymin)
				{
					// Increment total item height. 
					offset += textheight;
					continue;
				}

				// Calculate text position.
				ImVec2 pos(bb.Min.x, bb.Min.y + offset - ymin);
				ImRect linebb(pos, pos + ImVec2(bb.GetWidth(), textheight));

				// Split line into visible lines.
				std::vector<string> visibleLines = SplitTextInVisibleLines(line, font, lineheight, fontscale, wrapWidth);

				// Create a bounding box for each visible line and handle text selection.
				float32 vbboffset = 0.0f;
				for (const string& vline : visibleLines)
				{

					// Construct bounding box for the visible line.
					float32 offset;
					float32 width = CalcVisibleLineSize(vline, font, fontscale, 0, vline.size(), offset);
					ImRect vlinebb(pos, pos + ImVec2(width, vbboffset + lineheight));
					vbboffset += lineheight;

					ImGui::ItemAdd(vlinebb, lineID);


					// Handle user-interaction for selecting text.
					ImGuiButtonFlags bflags = ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_PressedOnClickReleaseAnywhere;
					bool hovered, held;
					bool released = ImGui::ButtonBehavior(vlinebb, lineID, &hovered, &held, bflags);

					if (held && !params._selection.selecting)
					{
						params._selection.reset();

						params._selection.selecting = true;

						params._selection.lineStart = i;
						params._selection.lineEnd = i;

						params._selection.charStart =
							params._selection.charEnd =
							GetCharacterPosition(line, font, lineheight, fontscale, vlinebb.Min, io.MousePos, wrapWidth);


						ImGui::MarkItemEdited(lineID);
					}
					else if (held && linebb.Contains(io.MousePos))
					{
						params._selection.lineEnd = i;
						params._selection.charEnd = GetCharacterPosition(line, font, lineheight, fontscale, vlinebb.Min, io.MousePos, wrapWidth);


						ImGui::MarkItemEdited(lineID);
					}
					else if (released)
					{
						params._selection.selecting = false;
						ImGui::MarkItemEdited(lineID);
					}


				}


				// Highlight background for selected text.
				if (params._selection.has())
				{
					int32 lstart = params._selection.lineStart, lend = params._selection.lineEnd;
					int32 cstart = params._selection.charStart, cend = params._selection.charEnd;

					// Swap whenever start and end are switched.
					if (lstart > lend)
					{
						std::swap(lstart, lend);
						std::swap(cstart, cend);
					}
					// Swap character indices based on size whenever 
					// only a single line is selected.
					else if (lstart == lend && cstart > cend)
					{
						std::swap(cstart, cend);
					}

					// Check if line is one of the selected lines.
					if (i >= lstart && i <= lend)
					{
						// Compute range of active characters.
						int32 lineCharStart = i == lstart ? cstart : 0;
						int32 lineCharEnd = i == lend ? cend : line.size();

						// Go over each of the visible lines and draw background
						float32 voffset = 0.0f;
						int32 current = 0;

						for (const string& vline : visibleLines)
						{
							// This visible line is before the selected region.
							if (current + vline.size() < lineCharStart)
							{
								voffset += lineheight;
								current += vline.size();
								continue;
							}

							// This visible line is beyond the selected region.
							if (current > lineCharEnd)
							{
								break;
							}

							// Calculate the character offset in the visible line.
							int32 characterOffset = current < lineCharStart ? lineCharStart - current : 0;
							int32 characterLimit = current + vline.size() > lineCharEnd ?
								lineCharEnd - current :
								vline.size();

							// Draw the background for the visible line.
							float32 hoffset;
							float32 width = CalcVisibleLineSize(vline, font, fontscale, characterOffset, characterLimit, hoffset);

							ImVec2 bgmin(linebb.Min.x + hoffset, linebb.Min.y + voffset);
							ImVec2 bgmax = bgmin + ImVec2(width, lineheight);

							drawlist->AddRectFilled(bgmin, bgmax, ImGui::GetColorU32(ImGuiCol_TextSelectedBg), style.FrameRounding);

							voffset += lineheight;
							current += vline.size();

						} // End of for-loop drawing backgrounds.

					} // End of if-statement checking if line is selected.

				} // End of check if the textbox contains a selection.

				drawlist->AddText(font, fontsize, pos, ImGui::GetColorU32(ImGuiCol_Text), line.c_str(), nullptr, wrapWidth);

				// Increment total item height. 
				offset += textheight;

			} // End of for-loop rendering the lines to the textbox.


			// Handle user-input for deselecting the selection.
			ImGuiButtonFlags bflags = ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_PressedOnClickReleaseAnywhere;
			bool hovered, held;
			bool released = ImGui::ButtonBehavior(bb, id, &hovered, &held, bflags);

			if (params._selection.has() &&
				(released ||
					(ImGui::IsKeyPressed(ImGuiKey_Escape) && !ImGui::IsAnyItemActive() && ImGui::IsWindowFocused())))
			{
				params._selection.reset();
				ImGui::SetActiveID(id, ImGui::GetCurrentWindow());
			}

			// Handle right-mouse clicks for copying text.
			// Inside the window that should react to right-clicks:
			if (ImGui::BeginPopupContextWindow("TextBoxContext", ImGuiPopupFlags_MouseButtonRight))
			{
				ImGui::BeginDisabled(!params._selection.has());
				if (ImGui::MenuItem((string(ICON_FA_COPY) + string(" Copy")).c_str()))
				{
					CopySelectionToClipboard(lines, params);
				}
				ImGui::EndDisabled();

				ImGui::EndPopup();
			}

			drawlist->PopClipRect();
		}

		void TextBox(const std::vector<string>& lines, TextBoxParams& params)
		{
			ImGuiWindowFlags wflags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

			if (!ImGui::Begin((params.title + string("##text_box")).c_str(), &params.open, wflags))
			{
				ImGui::End();
				return;
			}

			// Compute content sizes.
			ImVec2 pos = ImGui::GetCursorScreenPos();
			ImVec2 avail = ImGui::GetContentRegionAvail();
			ImGuiStyle& style = ImGui::GetStyle();

			ImRect bbTextBox(ImVec2(pos.x, pos.y), ImVec2(pos.x + avail.x - barwidth * OpenComm::GetWindow().m_ContentScaleX, pos.y + avail.y));
			ImRect bbScrollbar(ImVec2(pos.x + avail.x - barwidth * OpenComm::GetWindow().m_ContentScaleX, pos.y), ImVec2(pos.x + avail.x, pos.y + avail.y));

			// Compute the total size of the messages that were passed to the logger.
			float32 msgTotalHeight = 0;

			for (const string& line : lines)
			{
				msgTotalHeight += ImGui::CalcTextSize(line.c_str(), 0, false, bbTextBox.GetWidth() - style.FramePadding.x * 2.0f).y;
			}

			// Construct the GUIs.
			ImGui::ItemSize(bbTextBox);
			ImGui::SameLine();
			ImGui::ItemSize(bbScrollbar);

			// Construct scrollbar first to ensure right values for size and offset.
			VerticalScrollBarEx(params, msgTotalHeight, bbScrollbar);
			TextBoxEx(lines, params, msgTotalHeight, bbTextBox);

			// Handle scrolling with mouse wheel.
			ImGuiIO& io = ImGui::GetIO();

			// Handle scrolling the mousewheel for the window.
			if (ImGui::IsWindowHovered() && !ImGui::IsAnyItemActive())
			{
				// Check if currently scrolling.
				if (io.MouseWheel != 0 && !ImGui::IsKeyDown(ImGuiKey::ImGuiKey_LeftShift))
				{
					params._offset = ImClamp(params._offset - io.MouseWheel * 0.5f * ImGui::GetTextLineHeightWithSpacing(), 0.0f, bbTextBox.GetHeight() - params._barsize);
				}
			}

			if (ImGui::IsWindowFocused() && !ImGui::IsAnyItemActive())
			{
				// Copy-pase using ctrl + c.
				if (ImGui::IsKeyDown(ImGuiKey::ImGuiKey_LeftCtrl) && ImGui::IsKeyPressed(ImGuiKey::ImGuiKey_C))
				{
					CopySelectionToClipboard(lines, params);
				}
				// Select all using ctrl + a.
				if (ImGui::IsKeyDown(ImGuiKey::ImGuiKey_LeftCtrl) && ImGui::IsKeyPressed(ImGuiKey::ImGuiKey_A))
				{
					params._selection.lineStart = 0;
					params._selection.charStart = 0;

					params._selection.lineEnd = lines.size() - 1;
					params._selection.charEnd = lines.back().size();
				}
			}


			ImGui::End();

		}


	}; // End of namespace ImGUiEx.

}; // End of namespace app.
