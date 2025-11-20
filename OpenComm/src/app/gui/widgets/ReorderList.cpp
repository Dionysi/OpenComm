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
			// Height for the item.
			float32 height = itemHeight == 0 ? ImGui::GetTextLineHeightWithSpacing() : itemHeight;
			float32 width = ImGui::GetContentRegionAvail().x;


			ImGuiStyle& style = ImGui::GetStyle();
			ImGuiID id = ImGui::GetID((string("##reorder_item_") + std::to_string(params.itemCount)).c_str());
			ImVec2 pos = ImGui::GetCursorScreenPos();
			ImGuiIO& io = ImGui::GetIO();

			// Set next window size.
			//ImGui::SetNextWindowSize(ImVec2(width, height), ImGuiCond_Always);

			if (ImGui::GetActiveID() == id)
			{
				// Store the screen pos to restore.
				params.cursorScreenPosCheckpoint = ImGui::GetCursorScreenPos();
				ImGui::SetNextWindowPos(io.MousePos - params.clickStartOffset, ImGuiCond_Always);
			}
			

			if (!ImGui::BeginChild(id, ImVec2(width, height), 0, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
			{
				ImGui::EndChild();
				return false;
			}

			if (ImGui::GetActiveID() == id)
			{
				ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());
			}

			return true;
		}

		int32 EndReorderItem()
		{

			// Resulting value, indicating to the user whether an item needs to be swapped.
			int32 swapValue = -1;

			ImGui::EndChild();

			ImGuiIO& io = ImGui::GetIO();
			ImGuiStyle& style = ImGui::GetStyle();
			ImDrawList* drawlist = ImGui::GetCurrentWindow()->DrawList;

			ImVec2 min = ImGui::GetItemRectMin();
			ImVec2 max = ImGui::GetItemRectMax();
			ImRect bb(min, max);

			// Retrieve the window id.
			uint32 id = ImGui::GetItemID();

			// Restore the cursor pos if active item.
			if (ImGui::GetActiveID() == id)
			{
				ImGui::SetCursorScreenPos(params.cursorScreenPosCheckpoint + ImVec2(0.0f, bb.GetSize().y/*style.ItemSpacing.y*/));
				ImGui::Dummy(ImVec2());
			}

			// Handle user input.
			ImGuiButtonFlags flags = ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_PressedOnClickReleaseAnywhere | ImGuiButtonFlags_FlattenChildren;
			bool hovered = false, held = false, pressed = false;

			//if (bb.Contains(io.MousePos) && io.MouseDown[0])
			pressed = ImGui::ButtonBehavior(bb, id, &hovered, &held, flags);


			if (held || pressed)
			{
				// Claim interaction.
				ImGui::SetActiveID(id, ImGui::GetCurrentWindow());

				// Indicate that the current item started the click event.
				if (params.activeItemIndex == -1)
				{
					params.activeItemIndex = params.itemCount;
					params.clickStartOffset = io.MousePos - min;
				}

				ImGui::SetKeyOwner(ImGuiKey_Escape, id);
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