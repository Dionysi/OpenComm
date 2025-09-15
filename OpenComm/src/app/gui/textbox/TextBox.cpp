#include "TextBox.h"
#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>
#include "OpenComm.h"
#include "core/debug/Log.h"
#include "app/utilities/StringUtils.h"
#include "app/utilities/GuiTextRenderingUtils.h"
#include <IconFontCppHeaders/IconsFontAwesome7.h>

namespace app
{

	namespace ImGuiEx
	{
		constexpr float32 barwidth = 10.0f;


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
			float32 fontscale = lineheight / ImGui::GetFontSize(); // font->FontSize;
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

			for (int32 i = ImMax(0, (int32)lines.size() - 1000); i < lines.size(); i++)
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
				std::vector<string> visibleLines = SplitTextInVisibleLines(line, font, lineheight, fontsize, wrapWidth);

				// Create a bounding box for each visible line and handle text selection.
				float32 vbboffset = 0.0f;
				for (const string& vline : visibleLines)
				{
				 
					// Construct bounding box for the visible line.
					float32 offset;
					float32 width = CalcVisibleLineSize(vline, font, fontscale, 0, vline.size(), offset);
					ImRect vlinebb(pos, pos + ImVec2(width, vbboffset + lineheight));
					vbboffset += lineheight;
				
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
							GetCharacterPosition(line, font, lineheight, fontsize, fontscale, vlinebb.Min, io.MousePos, wrapWidth);
				
				
						ImGui::MarkItemEdited(lineID);
					}
					else if (held && linebb.Contains(io.MousePos))
					{
						params._selection.lineEnd = i;
						params._selection.charEnd = GetCharacterPosition(line, font, lineheight, fontsize, fontscale, vlinebb.Min, io.MousePos, wrapWidth);
				
				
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
					CopySelectionToClipboard(lines, 
						params._selection.lineStart, params._selection.charStart,
						params._selection.lineEnd, params._selection.charEnd);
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

			
			//for (const string& line : lines)
			for (int32 i = ImMax(0, (int32)lines.size() - 1000); i < lines.size(); i++)
			{
				const string& line = lines[i];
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
					CopySelectionToClipboard(lines,
						params._selection.lineStart, params._selection.charStart,
						params._selection.lineEnd, params._selection.charEnd);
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
