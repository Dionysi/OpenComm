#include "TextBox.h"
#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>
#include "OpenComm.h"
#include "core/debug/Log.h"

namespace app
{

	namespace ImGuiEx
	{
		constexpr float32 barwidth = 10.0f;

		/*
		* Calculate the position of the selected character in the string.
		* This function assumes that we render the text with the default
		* font and font scale.
		* @param[in] text				Text being hovered.
		* @param[in] pos				Text rendering position.
		* @param[in] mouse				Cursor position.
		* @param[in] wrapwidth			Text wrap width. If set to 0 assumes no wrap width.
		* @param[out] dx				Offset on x-axis where the character is located. Used for rendering
		*								background for highlighting the selected text.
		* @returns						The index of the character that the user is currently hovering over.
		*								Returns text.size() whenever out of bounds.
		*/
		int32 GetCharacterPosition(const string& text, ImVec2 pos, ImVec2 mouse, float32 wrapwidth, float32& dx)
		{
			// Line height. 
			ImFont* font = ImGui::GetIO().Fonts->Fonts[0];
			float32 lineheight = ImGui::GetTextLineHeight();
			float32 fontscale = lineheight / font->FontSize;

			// Calculate the - visible - line that the cursor is currently on.
			int32 line = int32((mouse.y - pos.y) / lineheight);

			// Invalid line.
			if (line < 0) return text.size();

			// Go over each of the characters until we reach the corresponding line.
			int32 i = 0;			// Current line index.
			int32 cidx = 0;			// Character index.


			// Begin and end pointer for the text characters.
			const char* begin = text.data();
			const char* end = begin + text.size();
			const char* current = begin;


			// Skip characters until we find the right line.
			while (i < line && current < end)
			{
				// Find wrapping positino.
				const char* lineEnd = font->CalcWordWrapPositionA(fontscale, current, end, wrapwidth);
				
				if (lineEnd == current)
				{
					lineEnd++;
				}

				// Advance to the next visible line.
				while (lineEnd < end && (*lineEnd == ' ' || *lineEnd == '\n' || *lineEnd == '\r')) lineEnd++;
				//while (lineEnd < end && *lineEnd == ' ') lineEnd++;

				current = lineEnd;
				i++;
			}

			// Find the end of the current line.
			const char* endCurrent = font->CalcWordWrapPositionA(fontscale, current, end, wrapwidth);
			if (endCurrent == current) endCurrent++;
			// Advance to the next visible line.
			while (endCurrent < end && (*endCurrent == ' ' || *endCurrent == '\n' || *endCurrent == '\r')) endCurrent++;
			//while (endCurrent < end && *endCurrent == ' ') endCurrent++;

			// Check if we went out of bounds.
			if (current == end)
			{
				return text.size();
			}

			// Advance within the visible line to the right character position.
			uint32 cp = 0;
			// Stores the glyph-advances.
			dx = 0.0f;


			while (current < endCurrent)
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
			return int32(current - begin);
		}


		void HorizontalScrollBarEx(TextBoxParams& params, float32 msgTotalHeight, ImRect bb)
		{
			// Compute scrollbar size based on the content size.
			if (msgTotalHeight < bb.GetHeight())
			{
				params._barsize = bb.GetHeight();
			}
			else
			{
				params._barsize = ImMax(bb.GetHeight() * (bb.GetHeight() / msgTotalHeight), 15.0f * OpenComm::GetWindow().m_ContentScaleY);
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
				ImGui::MarkItemEdited(id);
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

			ImGuiID id = ImGui::GetID("##text_box_content");
			ImGui::ItemAdd(bb, id);

			drawlist->PushClipRect(bb.Min, bb.Max);

			// Visible text region.
			float32 ymin = (msgTotalHeight / bb.GetHeight()) * params._offset;
			float32 ymax = ymin + (msgTotalHeight / bb.GetHeight()) * params._barsize;

			// Draw the lines to the screen. 
			float32 offset = 0.0f;
			float32 wrapWidth = bb.GetWidth();// -style.FramePadding.x * 2.0f;

			ImFont* font = io.Fonts->Fonts[0];
			float32 fontsize = ImGui::GetFontSize();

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

				// Handle text selection.
				ImRect linebb(pos, pos + ImVec2(bb.GetWidth(), textheight));

				ImGui::ItemAdd(linebb, lineID);

				ImGuiButtonFlags bflags = ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_PressedOnClickReleaseAnywhere;
				bool hovered, held;
				bool released = ImGui::ButtonBehavior(linebb, lineID, &hovered, &held, bflags);
				float32 dx;


				if (held && !params.selection.selecting)
				{
					params.selection.reset();

					params.selection.selecting = true;

					params.selection.lineStart = i;
					params.selection.lineEnd = i;

					params.selection.charStart =
						params.selection.charEnd = 
						GetCharacterPosition(line, linebb.Min, io.MousePos, wrapWidth, dx);


					ImGui::MarkItemEdited(lineID);
				}
				else if (held && linebb.Contains(io.MousePos))
				{
					params.selection.lineEnd = i;
					params.selection.charEnd = GetCharacterPosition(line, linebb.Min, io.MousePos, wrapWidth, dx);

					printf("%d\n", params.selection.charEnd);

					ImGui::MarkItemEdited(lineID);
				}
				else if (released)
				{
					params.selection.selecting = false;
					ImGui::MarkItemEdited(lineID);
				}

				if (params.selection.has() &&
					i >= ImMin(params.selection.lineStart, params.selection.lineEnd) &&
					i <= ImMax(params.selection.lineStart, params.selection.lineEnd))
				{
					drawlist->AddRectFilled(linebb.Min, linebb.Max, ImGui::GetColorU32(ImGuiCol_TextSelectedBg), style.FrameRounding);
				}
				drawlist->AddText(font, fontsize, pos, ImGui::GetColorU32(ImGuiCol_Text), line.c_str(), nullptr, wrapWidth);

				// Increment total item height. 
				offset += textheight;
			}


			ImGuiButtonFlags bflags = ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_PressedOnClickRelease;
			bool hovered, held;
			bool released = ImGui::ButtonBehavior(bb, id, &hovered, &held, bflags);

			if (params.selection.has() &&
				(released ||
					(ImGui::IsKeyPressed(ImGuiKey_Escape) && !ImGui::IsAnyItemActive() && ImGui::IsWindowFocused())))
			{
				params.selection.reset();
				ImGui::MarkItemEdited(id);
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
			HorizontalScrollBarEx(params, msgTotalHeight, bbScrollbar);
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


			ImGui::End();

		}


	}; // End of namespace ImGUiEx.

}; // End of namespace app.
