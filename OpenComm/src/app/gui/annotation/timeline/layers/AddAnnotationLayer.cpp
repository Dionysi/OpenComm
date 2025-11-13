#include "AddAnnotationLayer.h"
#include "OpenComm.h"
#include "app/utilities/PTSFormatUtils.h"

namespace app
{

	namespace ImGuiEx
	{

		AddAnnotationLayer::AddAnnotationLayer(AddAnnotationLayerParams params)
			: params(params)
		{
		}


		void AddAnnotationLayer::DrawGuiInternal(ImDrawList* drawlist, TimelineGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, int64 offset)
		{
			ImGuiID id = ImGui::GetID((string("##add_annotation_layer_") + std::to_string(actorID)).c_str());

			ImGui::SetKeyOwner(ImGuiKey_Escape, id);

			// Abort whenever the user presses escape.
			if (ImGui::IsKeyPressed(ImGuiKey_Escape))
			{
				active = false;
				params.onAbort(actorID);
			}

			if (!isSelectingEnd)
			{
				DrawSelectStart(id, drawlist, ctx, bb, layerIndex, actorID, offset);
			}
			else
			{
				// Always claim interaction whenever we are selecting.
				ImGui::SetHoveredID(id);
				ImGui::SetActiveID(id, ImGui::GetCurrentWindow());

				DrawSelectEnd(id, drawlist, ctx, bb, layerIndex, actorID, offset);
			}
		}

		void AddAnnotationLayer::DrawSelectStart(ImGuiID id, ImDrawList* drawlist, TimelineGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, int64 offset)
		{

			ImGuiStyle& style = ImGui::GetStyle();
			ImGuiIO& io = ImGui::GetIO();

			float32 contentScaleX = OpenComm::Window().m_ContentScaleX;

			TimelineGuiCtxInternal& ctxi = GetInternalCtx(ctx);

			// Retrieve visible area in ms of visible gui area.
			int32 msOffset = GetPresentatonTimeOffset(ctx); // We do not add the offset, since we want "project-time"
			int32 msVisible = GetVisibleMilliseconds(ctx);

			// Compute the number of milliseconds per pixel.
			float32 msPerPixel = (float32)msVisible / bb.GetWidth();


			// Check if user is hovering the layer.
			ImGuiButtonFlags flags = ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_PressedOnClickReleaseAnywhere;
			bool hovered, held;
			bool pressed = ImGui::ButtonBehavior(bb, id, &hovered, &held);


			ImVec2 cursor = io.MousePos;
			int64 cursorTime = msOffset + float32(cursor.x - bb.Min.x) * msPerPixel;

			// Draw the position of the cursor in the gui.
			if (hovered || held)
			{
				ImVec2 lineStart(cursor.x, bb.Min.y);
				ImVec2 lineEnd(cursor.x, bb.Max.y);
				drawlist->AddLine(lineStart, lineEnd, 0xFFFFFFFF, 1.0 * contentScaleX);

				string timeText = PTSFormatUtils::MillisecondsToString(cursorTime);
				ImVec2 textSize = ImGui::CalcTextSize(timeText.c_str());
				ImVec2 textPos(ImClamp(cursor.x, bb.Min.x, bb.Max.x - textSize.x - style.FramePadding.x), bb.Min.y + style.FramePadding.y);

				drawlist->AddRectFilled(textPos - style.FramePadding, textPos + style.FramePadding + textSize, ImGui::GetColorU32(ImGuiCol_FrameBg), style.FrameRounding);
				drawlist->AddText(textPos, ImGui::GetColorU32(ImGuiCol_Text), timeText.c_str());
			}

			if (held || pressed)
			{
				ImGui::SetActiveID(id, ImGui::GetCurrentWindow());
			}

			// Handle clicking. 
			if (pressed)
			{
				
				// Set the start value for the annotation.
				start = cursorTime + offset;

				// We are only selecting a keyframe.
				if (params.addKeyframe)
				{
					// Adding a keyframe: start == end.
					params.onAnnotationAdd(actorID, start, start);

					// Disable the layer.
					active = false;

					return;
				}

				// We are selecting a timespan, set state.
				isSelectingEnd = true;
			}

		}

		void AddAnnotationLayer::DrawSelectEnd(ImGuiID id, ImDrawList* drawlist, TimelineGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, int64 offset)
		{

			ImGuiStyle& style = ImGui::GetStyle();
			ImGuiIO& io = ImGui::GetIO();

			float32 contentScaleX = OpenComm::Window().m_ContentScaleX;

			TimelineGuiCtxInternal& ctxi = GetInternalCtx(ctx);

			// Retrieve visible area in ms of visible gui area.
			int32 msOffset = GetPresentatonTimeOffset(ctx);			// We do not add the offset, since we want "project-time"
			int32 msVisible = GetVisibleMilliseconds(ctx);

			// Compute the number of milliseconds per pixel.
			float32 msPerPixel = (float32)msVisible / bb.GetWidth();

			// Check if user is hovering the layer.
			ImGuiButtonFlags flags = ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_PressedOnClickRelease;
			bool hovered, held;
			bool pressed = ImGui::ButtonBehavior(bb, id, &hovered, &held);

			// Construct frame textbox.
			ImVec2 cursor = io.MousePos;
			int32 px1 = bb.Min.x + ((int32)start - (msOffset + offset)) / msPerPixel;
			int32 px2 = ImClamp(cursor.x, bb.Min.x, bb.Max.x);


			// Draw the overlay.
			ImU32 col = ImGui::GetColorU32(ImGuiCol_TextDisabled, 0.25f);
			drawlist->AddRectFilled(ImVec2(ImMin(px1, px2), bb.Min.y), ImVec2(ImMax(px1, px2), bb.Max.y), col, style.FrameRounding);
			// Highlight the start.
			drawlist->AddLine(ImVec2(px1, bb.Min.y), ImVec2(px1, bb.Max.y), 0xFFFFFFFF, 1.0f * contentScaleX);

			int64 cursorTime = msOffset + float32(cursor.x - bb.Min.x) * msPerPixel;


			// Draw timing on cursor.
			if (hovered)
			{
				string timeText = PTSFormatUtils::MillisecondsToString(cursorTime);
				ImVec2 textSize = ImGui::CalcTextSize(timeText.c_str());
				ImVec2 textPos(ImClamp(cursor.x, bb.Min.x, bb.Max.x - textSize.x - style.FramePadding.x), bb.Min.y + style.FramePadding.y);

				drawlist->AddRectFilled(textPos - style.FramePadding, textPos + style.FramePadding + textSize, ImGui::GetColorU32(ImGuiCol_FrameBg), style.FrameRounding);
				drawlist->AddText(textPos, ImGui::GetColorU32(ImGuiCol_Text), timeText.c_str());
			}


			// Handle user interaction.
			if (io.MouseClicked[0] && bb.Contains(cursor))
			{
				int64 end = cursorTime + offset;
				params.onAnnotationAdd(actorID, ImMin(start, end), ImMax(start, end));

				isSelectingEnd = false;

				// Disable the layer.
				active = false;
				return;
			}
		}

	}; // End of namespace ImGuiEx.

}; // End of namespace app.