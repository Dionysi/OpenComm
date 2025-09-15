#include "ReorderList.h"
#include <IconFontCppHeaders/IconsFontAwesome7.h>
#include <ImGui/imgui_internal.h>
#include <core/debug/Log.h>
#include <OpenComm.h>

namespace app
{
	namespace ImGuiEx
	{
		struct ReorderListInternal
		{
			/*
			* Stores the active widget id.
			*/
			ImGuiID activeWidgetID = 0;

			/*
			* Indicates whether the user is currently draggin any of the items.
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

			// Reset widget state.
			inline void Reset()
			{
				dragging = false;
				activeItemIndex = -1;
				hoveredItemIndex = -1;
				clickStartOffset = ImVec2();
			}

		} internal;

		/*
		* Draws an item label.
		* @param[in] label				Label to draw.
		* @param[in] width				Item width.
		* @param[in] index				Item index in the reorder list.
		* @param[in] params				Parameters for handling user interaction.
		*/
		void ItemLabelEx(const string& label, float32 width, int32 index, const ReorderListParams& params, const ImGuiID& wid,
			ImDrawList* drawlist, ImDrawListSplitter& splitter, int32 bgCh, int32 fgCh)
		{
			// Retrieve the drawlist.
			ImGuiStyle& style = ImGui::GetStyle();
			ImGuiIO& io = ImGui::GetIO();

			ImVec2 pos = ImGui::GetCursorScreenPos();
			ImVec2 size = ImVec2(width, ImGui::GetTextLineHeight()) + style.FramePadding * 2.0f;
			ImRect bb(pos, pos + size);

			string gripIcon(ICON_FA_GRIP_LINES);
			float32 gripIconWidth = ImGui::CalcTextSize(gripIcon.c_str()).x;

			// Register item to ImGui.
			ImGui::ItemSize(bb);

			ImGuiID id = ImGui::GetID((string("reorder_item_") + std::to_string(index)).c_str());

			// Check if we are currently dragging the item.
			if (internal.activeItemIndex == index && internal.dragging)
			{
				// Adjust the actual rendering position of the item.
				pos = io.MousePos - internal.clickStartOffset + style.FramePadding;
				splitter.SetCurrentChannel(drawlist, fgCh);
			}
			else
			{
				splitter.SetCurrentChannel(drawlist, bgCh);
			}


			// Draw background.
			ImU32 colBg =
				internal.activeItemIndex == index ? ImGui::GetColorU32(ImGuiCol_FrameBgActive, 0.3f) :
				(bb.Contains(io.MousePos) && (!ImGui::IsAnyItemActive() || ImGui::GetActiveID() == id)) ? ImGui::GetColorU32(ImGuiCol_FrameBgHovered) :
				ImGui::GetColorU32(ImGuiCol_FrameBg);

			drawlist->AddRectFilled(pos, pos + size, colBg, style.FrameRounding);

			// Draw label text.
			ImU32 colText = ImGui::GetColorU32(ImGuiCol_Text);
			drawlist->PushClipRect(pos, pos + size - ImVec2(gripIconWidth + style.FramePadding.x * 2.0f, 0.0f), true);
			drawlist->AddText(pos, colText, label.c_str());
			drawlist->PopClipRect();

			// Draw grip-icon.
			ImVec2 iconDrawPos(pos.x + size.x - gripIconWidth - style.FramePadding.x, pos.y);
			drawlist->AddText(iconDrawPos, colText, gripIcon.c_str());


			// Restore channel to background.
			splitter.SetCurrentChannel(drawlist, bgCh);


			// Handle user input.
			ImGuiButtonFlags flags = ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_PressedOnClickReleaseAnywhere;
			bool hovered = false, held = false;
			bool pressed = ImGui::ButtonBehavior(bb, id, &hovered, &held, flags);


			if (held || pressed)
			{
				// Claim interaction.
				ImGui::SetActiveID(id, ImGui::GetCurrentWindow());

				// Indicate that the current item started the click event.
				if (internal.activeItemIndex == -1)
				{
					internal.activeItemIndex = index;
					internal.clickStartOffset = io.MousePos - pos;
				}

				ImGui::SetKeyOwner(ImGuiKey_Escape, id);
			}


			// Handle releasing of click.
			// Do this before resetting the hovered item index.
			if (pressed)
			{
				// Swap with other item.
				if (internal.hoveredItemIndex >= 0)
				{
					params.onItemMove(internal.activeItemIndex, internal.hoveredItemIndex);
				}

				// Reset the internal state.
				internal.Reset();
			}

			// Check if this is the currently active item.
			if (internal.activeItemIndex == index)
			{

				// Reset the hovered item index.
				internal.hoveredItemIndex = -1;

				if (ImAbs(io.MouseDelta.x) > (2.0f * OpenComm::GetWindow().m_ContentScaleX) || 
					ImAbs(io.MouseDelta.y) > (2.0f * OpenComm::GetWindow().m_ContentScaleY))
				{
					internal.dragging = true;
				}

				// Exit interaction on escape pressed.
				if (ImGui::IsKeyPressed(ImGuiKey_Escape, ImGuiInputFlags_None, id))
				{
					internal.Reset();
					ImGui::SetActiveID(0, ImGui::GetCurrentWindow());
				}
			}
			// Another item is actively dragged.
			else if (internal.activeItemIndex >= 0 && internal.dragging)
			{
				// Check if active item is dragged over current.
				if (bb.Contains(io.MousePos))
				{
					// Draw outline.
					drawlist->AddRect(bb.Min, bb.Max, ImGui::GetColorU32(ImGuiCol_FrameBgHovered), style.FrameRounding, 0, OpenComm::GetWindow().m_ContentScaleY);
					internal.hoveredItemIndex = index;
				}
			}

		}

		void ReorderList(const std::vector<string>& list, const ReorderListParams& params, ImVec2 size, string _id)
		{
			ImGuiWindow* window = ImGui::GetCurrentWindow();
			if (window->SkipItems) return;


			ImGuiID wid = ImGui::GetID(_id.empty() ? "##reorder_list" : _id.c_str());
			
			// Construct child-window for internal scrolling.
			if (!ImGui::BeginChild(wid, size, false, ImGuiChildFlags_AutoResizeY))
			{
				ImGui::EndChild();
				return;
			}

			ImVec2 wpos = ImGui::GetCursorScreenPos();
			ImVec2 avail = ImGui::GetContentRegionAvail();
			core::Debug::Log("List   (%f, %f) (%f, %f)", wpos.x, wpos.y, avail.x, avail.y);
			ImRect bb(wpos, wpos + avail);

			ImGui::PushClipRect(bb.Min, bb.Max, false);


			ImGuiStyle& style = ImGui::GetStyle();

			// Check if window just dissappeared.
			if (!ImGui::IsWindowFocused() && internal.activeWidgetID == wid)
			{
				internal.Reset();
				internal.activeWidgetID = 0;
			}

			// Check if window is appearing.
			if ((ImGui::IsWindowFocused() || ImGui::IsWindowAppearing()) && internal.activeWidgetID == 0)
			{
				internal.Reset();
				internal.activeWidgetID = wid;
			}

			float32 width = bb.GetWidth();

			// Calculate maximum item width.
			if (width <= 0.0f)
			{
				const ImVec2 avail = ImGui::GetContentRegionAvail();

				for (const string& item : list)
				{
					float32 iWidth = ImGui::CalcTextSize(item.c_str()).x;
					width = ImMax(width, iWidth);
				}

				width = ImMax(avail.x, width);
			}

			string deleteIcon(ICON_FA_TRASH);
			string modifyIcon(ICON_FA_PENCIL);

			// Calculate element sizes.
			const float32 minButtonWidth = 32.0f * OpenComm::GetWindow().m_ContentScaleX;
			float32 deleteIconWidth = ImMax(ImGui::CalcTextSize(deleteIcon.c_str()).x, minButtonWidth);
			float32 modifyIconWidth = ImMax(ImGui::CalcTextSize(modifyIcon.c_str()).x, minButtonWidth);

			float32 itemWidth = width - deleteIconWidth - modifyIconWidth - style.ItemSpacing.x * 2.0f;

			// Render each of the items in the list.
			// Do not use for each since we may modify the collection
			// within the for-loop.

			ImDrawList* drawlist = ImGui::GetCurrentWindow()->DrawList;
			ImDrawListSplitter splitter;
			splitter.Split(drawlist, 2);


			for (int i = 0; i < list.size(); i++)
			{
				const string& item = list[i];

				// Draw the item label.
				ItemLabelEx(item, itemWidth, i, params, wid, drawlist, splitter, 0, 1);

				ImGui::SameLine(0.0f, style.ItemSpacing.x);
				if (ImGui::Button((modifyIcon + string("##_") + std::to_string(i)).c_str(), ImVec2(modifyIconWidth, 0.0f)))
				{
					params.onItemModify(i);
				}
				
				ImGui::SameLine(0.0f, style.ItemSpacing.x);
				if (ImGui::Button((deleteIcon + string("##_") + std::to_string(i)).c_str(), ImVec2(deleteIconWidth, 0.0f)))
				{
					params.onItemDelete(i);
				}
			}

			splitter.Merge(drawlist);

			ImGui::PopClipRect();
			ImGui::EndChild();
		}

	}; // End of namespace ImGuiEx.


}; // End of namespace app.
