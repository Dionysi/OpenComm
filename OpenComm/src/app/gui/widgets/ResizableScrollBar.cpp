#include "ResizableScrollBar.h"
#include <ImGui/imgui_internal.h>

namespace app
{

	namespace ImGuiEx
	{

		void ResizableScrollBarEx(ResizableScrollBarParams params, float32& maxwidth, const ImRect bb)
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
			ImVec2 posBar = ImVec2(bb.Min.x + params.offset, bb.Min.y);
			ImVec2 sizeBar = ImVec2(ImMax(0.0f, params.width), bb.GetHeight());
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
			ImVec2 handleSize(bb.GetHeight() * 0.5f, bb.GetHeight());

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

			float32 minBarWidth = handleSize.x * 2.1f;

			// Constraint bar properties.
			float32 oldWidth = params.width, oldOffset = params.offset;
			params.width = ImClamp(params.width, minBarWidth, bb.GetWidth());
			params.offset = ImClamp(params.offset, 0.0f, bb.GetWidth() - params.width);

			if (oldWidth != params.width) params.onResize(params.width, params.offset);
			if (oldOffset != params.offset) params.onScroll(params.offset);

			bool leftHovered = false, leftHeld = false;
			const bool leftPressed = ImGui::ButtonBehavior(bbLeft, idLeft, &leftHovered, &leftHeld, flags);

			if (leftHeld)
			{
				// Compute the new size for the scrollbar.
				float32 dx = io.MouseDelta.x;
				float32 width = ImClamp(params.width - dx, minBarWidth, bb.GetWidth());

				if (width != params.width)
				{
					float32 offset = ImClamp(params.offset + dx, 0.0f, bb.GetWidth() - width);

					params.onResize(width, offset);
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
				float32 width = ImClamp(params.width + dx, minBarWidth, bb.GetWidth());

				if (width != params.width)
				{
					float32 offset = ImClamp(params.offset, 0.0f, bb.GetWidth() - width);

					params.onResize(width, offset);
					ImGui::MarkItemEdited(idRight);
					ImGui::RenderNavHighlight(bbRight, idRight);
				}
			}



			// Check if bar is within allower bounds.
			if (!leftHeld && !rightHeld)
			{
				// Check if out-of-bounds.
				float32 width = ImClamp(params.width, minBarWidth, bb.GetWidth());

				if (width != params.width)
				{
					float32 offset = ImClamp(params.offset, 0.0f, bb.GetWidth() - width);
					params.onResize(width, offset);
				}
			}

			// ButtonBehavior drives hover/held/pressed and active ID
			bool barHovered = false, barHeld = false;
			const bool barPressed = ImGui::ButtonBehavior(bbBar, idBar, &barHovered, &barHeld, flags);

			if (barHeld)
			{
				// Compute the new offset.
				float32 offset = ImClamp(params.offset + io.MouseDelta.x,
					0.0f, bb.GetWidth() - params.width);

				// Call the callback function.
				if (offset != params.offset)
				{
					params.onScroll(offset);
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
					0.0f, bb.GetWidth() - params.width);

				// Call the callback function.
				if (offset != params.offset)
				{
					params.onScroll(offset);
					ImGui::MarkItemEdited(idFull);
					ImGui::RenderNavHighlight(bb, idFull);
				}
			}

			bool accumHover = barHovered || bgHovered || rightHovered || leftHovered;
			bool accumHeld = barHeld || bgHeld || rightHeld || leftHeld;
			if (accumHover && !accumHeld)
			{

				if (io.MouseWheel != 0)
				{

					// Holds shift --> zooming.
					// For some reason, io.ModShift or ImGuiKey_ModShift hangs after being released by the user.
					if (ImGui::IsKeyDown(ImGuiKey_LeftShift) || ImGui::IsKeyDown(ImGuiKey_RightShift))
					{
						float32 width = ImClamp(params.width - io.MouseWheel * 15.0f, minBarWidth, bb.GetWidth());
						if (width != params.width)
						{
							float32 offset = ImClamp(params.offset, 0.0f, bb.GetWidth() - width);
							params.onResize(width, offset);
							ImGui::MarkItemEdited(idBar);
							ImGui::RenderNavHighlight(bbBar, idBar);
						}
					}
					// No shift --> scrolling.
					else
					{
						// Compute the new offset.
						float32 offset = ImClamp(params.offset - io.MouseWheel * 15.0f,
							0.0f, bb.GetWidth() - params.width);

						// Call the callback function.
						if (offset != params.offset)
						{
							params.onScroll(offset);
							ImGui::MarkItemEdited(idBar);
							ImGui::RenderNavHighlight(bbBar, idBar);
						}
					}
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

		void ResizableScrollBar(ResizableScrollBarParams params, float32& maxwidth, string id)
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

			ResizableScrollBarEx(params, maxwidth, bb);

			ImGui::PopID();

			return;
		}

	}; // End of namespace ImGuiEx.

}; // End of namespace app.