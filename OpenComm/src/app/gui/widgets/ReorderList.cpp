#include "ReorderList.h"
#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>
#include "OpenComm.h"

namespace app
{

	namespace ImGuiEx
	{

		struct
		{
			/*
			* ID of the active ReorderList.
			*/
			ImGuiID activeWidgetID = 0;

			/*
			* Indicates if the user is currently dragging an item.
			*/
			bool dragging = false;

			/*
			* Item index of the item that started the dragging interaction.
			*/
			int32 activeItemIndex = -1;
			/*
			* The item index that is being hovered by the active item.
			*/
			int32 hoveredItemIndex = -1;

			/*
			* Offset where the user started dragging the item.
			* Prevents ugly "jumps" in drawing the item while
			* starting to drag.
			*/
			ImVec2 clickStartOffset = ImVec2();

			/*
			* Number of items in the reorder list.
			*/
			int32 itemCount = 0;

			/*
			* Used to restore the cursor screen pos after the dragged window.
			*/
			ImVec2 cursorScreenPosCheckpoint;

			// Reset widget state.
			inline void Reset()
			{
				dragging = false;
				activeItemIndex = -1;
				hoveredItemIndex = -1;
			}

		} params;

		bool BeginReorderList(const char* id, float32 width)
		{
			ImGuiWindow* window = ImGui::GetCurrentWindow();
			if (window->SkipItems) return false;

			ImGuiID wid = ImGui::GetID(id);

			// Construct child-window for internal scrolling.
			if (!ImGui::BeginChild(wid, ImVec2(width, 0.0f), ImGuiChildFlags_AutoResizeY))
			{
				ImGui::EndChild();
				return false;
			}


			// Reset the item count.
			params.itemCount = 0;


			ImGuiStyle& style = ImGui::GetStyle();

			// Check if window just dissappeared.
			if (!ImGui::IsWindowFocused() && params.activeWidgetID == wid)
			{
				params.Reset();
				params.activeWidgetID = 0;
			}

			// Check if window is appearing.
			if ((ImGui::IsWindowFocused() || ImGui::IsWindowAppearing()) && params.activeWidgetID == 0)
			{
				params.Reset();
				params.activeWidgetID = wid;
			}

			return true;
		}

		void EndReorderList()
		{
			ImGui::EndChild();
		}

		bool BeginReorderItem(float32 itemHeight)
		{
			// Retrieve parent window contents.
			ImGuiIO& io = ImGui::GetIO();
			ImGuiWindow* parent = ImGui::GetCurrentWindow();
			ImRect parentClip = parent->InnerClipRect;	// Visible screen rect.

			// Retrieve current window position and size.
			ImVec2 wpos = ImGui::GetCursorScreenPos();
			ImVec2 avail = ImGui::GetContentRegionAvail();

			// Construct window rect.
			ImRect wbb(wpos, wpos + ImVec2(avail.x, itemHeight > 0 ? itemHeight : ImGui::GetTextLineHeightWithSpacing()));

			// Reserve space for window in parent.
			ImGui::Dummy(wbb.GetSize());

			// Intersect window bb against parent clipping rectangle.
			if (!wbb.Overlaps(parentClip))
			{
				// Nothing visible, skip window.
				return false;
			}

			ImVec2 isMin = ImVec2(
				ImMax(wbb.Min.x, parentClip.Min.x),
				ImMax(wbb.Min.y, parentClip.Min.y)
			);
			ImVec2 isMax = ImVec2(
				ImMin(wbb.Max.x, parentClip.Max.x),
				ImMin(wbb.Max.y, parentClip.Max.y)
			);

			ImVec2 windowSize = isMax - isMin;

			string name = string("##reorder_item_") + std::to_string(params.itemCount);

			// Remove padding to make content alignment exact for item.
			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
			ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
			ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, ImVec2(1.0f, 1.0f));

			ImGuiID active = ImGui::GetActiveID();
			ImGuiID id = ImGui::GetID(name.c_str());

			if (params.activeItemIndex == params.itemCount)
			{
				// Anchor the item-window to the same viewport as parent
				ImGui::SetNextWindowViewport(parent->Viewport->ID);

				// Set window position/size to correspond with clip rect.
				ImGui::SetNextWindowPos(io.MousePos - params.clickStartOffset, ImGuiCond_Always);
				ImGui::SetNextWindowSize(wbb.GetSize(), ImGuiCond_Always);
			}
			else
			{
				// Anchor the item-window to the same viewport as parent
				ImGui::SetNextWindowViewport(parent->Viewport->ID);

				// Set window position/size to correspond with clip rect.
				ImGui::SetNextWindowPos(isMin, ImGuiCond_Always);
				ImGui::SetNextWindowSize(windowSize, ImGuiCond_Always);
			}

			if (!ImGui::Begin(name.c_str(), 0,
				ImGuiWindowFlags_NoScrollbar |
				ImGuiWindowFlags_NoScrollWithMouse |
				ImGuiWindowFlags_NoDecoration |
				ImGuiWindowFlags_NoMove |
				ImGuiWindowFlags_NoFocusOnAppearing |
				ImGuiWindowFlags_NoDocking
			))
			{
				ImGui::End();
				params.itemCount++;
				ImGui::PopStyleVar(3); // ImGuiStyleVar_WindowPadding, ImGuiStyleVar_WindowBorderSize, ImGuiStyleVar_WindowMinSize
				return false;
			}

			// Shift cursor back such that items are drawn at the correct place.
			ImVec2 cursor = ImGui::GetCursorScreenPos();
			ImGui::SetCursorScreenPos(cursor - (isMin - wbb.Min));


			return true;

		}

		int32 EndReorderItem()
		{
			int32 swapValue = -1;

			ImGuiIO& io = ImGui::GetIO();
			ImGuiStyle& style = ImGui::GetStyle();
			ImDrawList* drawlist = ImGui::GetCurrentWindow()->DrawList;

			// Retrieve window position/size before finalizing.
			ImVec2 pos = ImGui::GetWindowPos();
			ImVec2 size = ImGui::GetWindowSize();
			ImRect bb(pos, pos + size);

			// Check for Interaction with the window.
			ImGuiButtonFlags flags = ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_PressedOnClickReleaseAnywhere | ImGuiButtonFlags_FlattenChildren;
			bool hovered = false, held = false, pressed = false;

			ImGuiID id = ImGui::GetCurrentWindow()->ID;
			pressed = ImGui::ButtonBehavior(bb, id, &hovered, &held, flags);

			// Draw outine to indicate interaction.
			if (hovered)
			{
				drawlist->AddRect(bb.Min, bb.Max, ImGui::GetColorU32(ImGuiCol_FrameBgHovered), style.FrameRounding, 0, OpenComm::Window().m_ContentScaleY);
			}
			if (held)
			{
				drawlist->AddRect(bb.Min, bb.Max, ImGui::GetColorU32(ImGuiCol_FrameBgActive), style.FrameRounding, 0, OpenComm::Window().m_ContentScaleY);
			}

			ImGui::End();
			ImGui::PopStyleVar(3); // ImGuiStyleVar_WindowPadding, ImGuiStyleVar_WindowBorderSize, ImGuiStyleVar_WindowMinSize

			if (held || pressed)
			{
				ImGui::SetActiveID(id, ImGui::GetCurrentWindow());
				io.WantCaptureKeyboard = true;
				//ImGui::SetKeyOwner(ImGuiKey_Escape, id);

				// Indicate that the current item started the click event.
				if (params.activeItemIndex == -1)
				{
					params.activeItemIndex = params.itemCount;
					params.clickStartOffset = io.MousePos - pos;
				}

			}

			// Handle releasing of click.
			// Do this before resetting the hovered item index.
			if (pressed)
			{
				// Swap with other item.
				if (params.hoveredItemIndex >= 0)
				{
					swapValue = params.hoveredItemIndex;
				}

				// Reset the internal state.
				params.Reset();
			}

			// Check if this is the currently active item.
			if (params.activeItemIndex == params.itemCount)
			{

				// Reset the hovered item index.
				params.hoveredItemIndex = -1;

				if (ImAbs(io.MouseDelta.x) > (2.0f * OpenComm::Window().m_ContentScaleX) ||
					ImAbs(io.MouseDelta.y) > (2.0f * OpenComm::Window().m_ContentScaleY))
				{
					params.dragging = true;
				}

				// Exit interaction on escape pressed.
				if (ImGui::IsKeyPressed(ImGuiKey_Escape, ImGuiInputFlags_None, id))
				{
					params.Reset();
					ImGui::SetActiveID(0, ImGui::GetCurrentWindow());
				}
			}
			// Another item is actively dragged.
			else if (params.activeItemIndex >= 0 && params.dragging)
			{
				// Check if active item is dragged over current.
				if (bb.Contains(io.MousePos))
				{
					// Draw outline.
					drawlist->AddRect(bb.Min, bb.Max, ImGui::GetColorU32(ImGuiCol_FrameBgHovered), style.FrameRounding, 0, OpenComm::Window().m_ContentScaleY);
					params.hoveredItemIndex = params.itemCount;
				}
			}

			params.itemCount++;
			return swapValue;
		}

	}; // End of namespace ImGuiEx.

}; // End of namespace app.