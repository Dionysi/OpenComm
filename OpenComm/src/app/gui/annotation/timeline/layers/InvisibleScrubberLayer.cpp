#include "InvisibleScrubberLayer.h"
#include "core/debug/Log.h"
#include "app/utilities/PTSFormatUtils.h"
#include "OpenComm.h"

namespace app
{

	namespace ImGuiEx
	{

		InvisibleScrubberLayer::InvisibleScrubberLayer(std::function<void(int64)> onScrubbing, std::function<void(int64)> onScrubbingEnd)
			: onScrubbing(onScrubbing), onScrubbingEnd(onScrubbingEnd)
		{
		}


		void InvisibleScrubberLayer::DrawGuiInternal(ImDrawList* drawlist, TimelineGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, int64 offset)
		{
			// Register the bounding box for user input.
			ImGuiID id = ImGui::GetID((string("##invisible_scrubber_layer_") + std::to_string(layerIndex)).c_str());

			// Add an item the size of the entire content region to catch
			// user input for scrubbing on the timeline.
			if (!ImGui::ItemAdd(bb, id))
			{
				return;
			}
			// Allow subsequent items to overlap this one.
			ImGui::SetItemAllowOverlap();

			// Internal context information.
			TimelineGuiCtxInternal& ctxi = GetInternalCtx(ctx);

			ImVec2 bbSize = bb.GetSize();

			ImGuiStyle& style = ImGui::GetStyle();
			ImGuiIO& io = ImGui::GetIO();


			// Retrieve the total number of milliseconds visible in the timeline.
			float32 nbVisibleMilliseconds = GetVisibleMilliseconds(ctx);
			float32 msPerPixel = nbVisibleMilliseconds / bbSize.x;
			int32 ptsOffset = GetPresentatonTimeOffset(ctx);



			/* Handle user input. */

			// ButtonBehavior drives hover/held/pressed and active ID
			bool hovered = false, held = false;
			const ImGuiButtonFlags flags = ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_PressedOnClickReleaseAnywhere;
			const bool released = ImGui::ButtonBehavior(bb, id, &hovered, &held, flags);

			if (!held && hovered)
			{
				
				if (io.MouseWheel != 0)
				{

					// Holds shift --> zooming.
					// For some reason, io.ModShift or ImGuiKey_ModShift hangs after being released by the user.
					if (ImGui::IsKeyDown(ImGuiKey_LeftShift) || ImGui::IsKeyDown(ImGuiKey_RightShift))
					{
						ctxi.scrollBarWidth = ImMin(ctxi.scrollBarWidth - io.MouseWheel * 15.0f, ctxi.scrollBarMaxWidth);
						ctxi.scrollBarOffset = ImClamp(ctxi.scrollBarOffset, 0.0f, ctxi.scrollBarMaxWidth - ctxi.scrollBarWidth);
					}
					// No shift --> scrolling.
					else
					{
						// Compute the new offset.
						ctxi.scrollBarOffset = ImClamp(ctxi.scrollBarOffset - io.MouseWheel * 15.0f,
							0.0f, ctxi.scrollBarMaxWidth - ctxi.scrollBarWidth);
					}
					ImGui::SetActiveID(id, ImGui::GetCurrentWindow());
				}
			}

			if (released || held)
			{
				// Compute the mouse pts.
				int64 mpts = ImClamp
				(
					int64(ptsOffset + ImClamp((io.MousePos.x - bb.Min.x), 0.0f, bb.Max.x) * msPerPixel),
					ctx.minPts,
					ctx.maxPts
				);

				ImGui::SetActiveID(id, ImGui::GetCurrentWindow());
				//ImGui::MarkItemEdited(id);

				// Call the correct callback function.
				released ? onScrubbingEnd(mpts) : onScrubbing(mpts);
			}


			// Draw a vertical line to indicate the current pts.
			if (ctx.pts >= ptsOffset && ctx.pts <= ptsOffset + nbVisibleMilliseconds)
			{
				// Compute the position for the line.
				float32 xpos = bb.Min.x + (ctx.pts - ptsOffset) / msPerPixel;

				drawlist->AddLine(ImVec2(xpos, bb.Min.y), ImVec2(xpos, bb.Max.y), 0xFF0000FF, 1.0 * OpenComm::Window().m_ContentScaleX);
			}
		}




	}; // End of namespace ImGuiEx.

}; // End of namespace app.
