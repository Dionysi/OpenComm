#include "ResizableScrollBar.h"
#include <ImGui/imgui_internal.h>

namespace app
{

	namespace ImGuiEx
	{

		void ResizableScrollBarEx(ResizableScrollBarParams m_TextboxParams, float32& maxwidth, const ImRect bb)
		{
			ImGuiWindow* window = ImGui::GetCurrentWindow();

			// Construct scroll bar gui.
			ImDrawList* dl = window->DrawList;
			const ImGuiStyle& s = ImGui::GetStyle();
			ImGuiIO& io = ImGui::GetIO();

			maxwidth = bb.GetWidth();

			// Layout & add item to the nav/input system
			ImGui::ItemSize(bb);


			// Construct background.
			ImGuiID idFull = ImGui::GetID("##scrollbar");
			if (!ImGui::ItemAdd(bb, idFull))
			{
				return;
			}


			// Construct the main scroll bar.
			ImVec2 posBar = ImVec2(bb.Min.x + m_TextboxParams.offset, bb.Min.y);
			ImVec2 sizeBar = ImVec2(m_TextboxParams.width, bb.GetHeight());
			ImRect bbBar(posBar, posBar + sizeBar);

			// Register main scroll bar.
			const ImGuiButtonFlags flags = ImGuiButtonFlags_MouseButtonLeft;
			ImGui::ItemSize(bbBar);

			ImGuiID idBar = ImGui::GetID("##scrollbar_main");

			if (!ImGui::ItemAdd(bbBar, idBar))
			{
				return;
			}

			// Construct left handle.
			ImVec2 handleSize(bb.GetHeight(), bb.GetHeight());

			ImVec2 posLeft = bbBar.Min;
			ImRect bbLeft(posLeft, posLeft + handleSize);

			// Register left handle.
			ImGuiID idLeft = ImGui::GetID("##handle_left");
			if (!ImGui::ItemAdd(bbLeft, idLeft))
			{
				return;
			}

			// Construct right handle.
			ImVec2 posRight = bbBar.Max - handleSize;
			ImRect bbRight(posRight, posRight + handleSize);


			// Register right handle.
			ImGuiID idRight = ImGui::GetID("##handle_right");
			if (!ImGui::ItemAdd(bbRight, idRight))
			{
				return;
			}

			// Handle input for the left and right bar handles.

			bool leftHovered = false, leftHeld = false;
			const bool leftPressed = ImGui::ButtonBehavior(bbLeft, idLeft, &leftHovered, &leftHeld, flags);

			if (leftHeld)
			{
				// Compute the new size for the scrollbar.
				float32 dx = io.MouseDelta.x;
				float32 width = ImClamp(m_TextboxParams.width - dx, handleSize.x * 2.5f, bb.GetWidth());

				if (width != m_TextboxParams.width)
				{
					float32 offset = ImClamp(m_TextboxParams.offset + dx,
						0.0f, bb.GetWidth() - width);

					m_TextboxParams.onResize(width, offset);
					ImGui::MarkItemEdited(idLeft);
					ImGui::RenderNavHighlight(bbLeft, idLeft);
				}
			}


			bool rightHovered = false, rightHeld = false;
			const bool rightPressed = ImGui::ButtonBehavior(bbRight, idRight, &rightHovered, &rightHeld, flags);

			if (rightHeld)
			{
				// Compute the new size for the scrollbar.
				float32 dx = io.MouseDelta.x;
				float32 width = ImClamp(m_TextboxParams.width + dx, handleSize.x * 2.5f, bb.GetWidth());

				if (width != m_TextboxParams.width)
				{
					float32 offset = ImClamp(m_TextboxParams.offset,
						0.0f, bb.GetWidth() - width);

					m_TextboxParams.onResize(width, offset);
					ImGui::MarkItemEdited(idRight);
					ImGui::RenderNavHighlight(bbRight, idRight);
				}
			}

			// ButtonBehavior drives hover/held/pressed and active ID
			bool barHovered = false, barHeld = false;
			const bool barPressed = ImGui::ButtonBehavior(bbBar, idBar, &barHovered, &barHeld, flags);

			if (barHeld)
			{
				// Compute the new offset.
				float32 offset = ImClamp(m_TextboxParams.offset + io.MouseDelta.x,
					0.0f, bb.GetWidth() - m_TextboxParams.width);

				// Call the callback function.
				if (offset != m_TextboxParams.offset)
				{
					m_TextboxParams.onScroll(offset);
					ImGui::MarkItemEdited(idBar);
					ImGui::RenderNavHighlight(bbBar, idBar);
				}
			}

			// ButtonBehavior drives hover/held/pressed and active ID
			bool bgHovered = false, bgHeld = false;
			const bool bgPressed = ImGui::ButtonBehavior(bb, idFull, &bgHovered, &bgHeld, flags);

			if (bgHeld)
			{
				// Compute the new offset.
				float32 offset = ImClamp((io.MousePos.x - bb.Min.x) - bbBar.GetWidth() * 0.5f,
					0.0f, bb.GetWidth() - m_TextboxParams.width);

				// Call the callback function.
				if (offset != m_TextboxParams.offset)
				{
					m_TextboxParams.onScroll(offset);
					ImGui::MarkItemEdited(idFull);
					ImGui::RenderNavHighlight(bb, idFull);
				}
			}



			// Render the GUI.
			dl->PushClipRect(bb.Min, bb.Max, true);

			// Draw the background.
			dl->AddRectFilled(bb.Min, bb.Max, ImGui::GetColorU32(ImGuiCol_FrameBg), s.FrameRounding);
			
			ImU32 barcol = (barHeld || bgHeld) ? ImGui::GetColorU32(ImGuiCol_ButtonActive) :
				(barHovered || bgHovered) ? ImGui::GetColorU32(ImGuiCol_ButtonHovered) :
				ImGui::GetColorU32(ImGuiCol_Button);

			dl->AddRectFilled(bbBar.Min, bbBar.Max, barcol, s.FrameRounding);


			ImU32 leftcol = leftHeld ? ImGui::GetColorU32(ImGuiCol_ButtonActive) :
				leftHovered ? ImGui::GetColorU32(ImGuiCol_ButtonHovered) :
				ImGui::GetColorU32(ImGuiCol_Button);

			dl->AddRectFilled(bbLeft.Min, bbLeft.Max, leftcol, s.FrameRounding);


			ImU32 rightcol = rightHeld ? ImGui::GetColorU32(ImGuiCol_ButtonActive) :
				rightHovered ? ImGui::GetColorU32(ImGuiCol_ButtonHovered) :
				ImGui::GetColorU32(ImGuiCol_Button);

			dl->AddRectFilled(bbRight.Min, bbRight.Max, rightcol, s.FrameRounding);


			dl->PopClipRect();

		}

		void ResizableScrollBar(ResizableScrollBarParams m_TextboxParams, float32& maxwidth, string id)
		{

			ImGuiWindow* window = ImGui::GetCurrentWindow();

			if (window->SkipItems)
				return;

			// Resolve size / bounding box
			const ImVec2 avail = ImGui::GetContentRegionAvail();
			const ImVec2 pos = ImGui::GetCursorScreenPos();

			const ImRect bb{ pos, pos + avail };

			if (id.empty())
			{
				id = string("##resizable_scroll_bar");
			}

			ImGui::PushID(ImGui::GetID(id.c_str()));

			ResizableScrollBarEx(m_TextboxParams, maxwidth, bb);

			ImGui::PopID();

			return;
		}

	}; // End of namespace ImGuiEx.

}; // End of namespace app.