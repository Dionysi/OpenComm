#include "ScrubberLayer.h"
#include "app/utilities/GuiTextScaleUtils.h"
#include "core/debug/Log.h"
#include "app/utilities/PTSFormatUtils.h"
#include "OpenComm.h"

namespace app
{

	namespace ImGuiEx
	{

		ScrubberLayer::ScrubberLayer(std::function<void(int64)> onScrubbing, std::function<void(int64)> onScrubbingEnd)
			: onScrubbing(onScrubbing), onScrubbingEnd(onScrubbingEnd)
		{
		}


		void ScrubberLayer::DrawGuiInternal(ImDrawList* drawlist, TimelineGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, int64 offset)
		{
			// Register the bounding box for user input.
			ImGuiID id = ImGui::GetID((string("##scrubber_layer_") + std::to_string(layerIndex)).c_str());

			// Add an item the size of the entire content region to catch
			// user input for scrubbing on the timeline.
			if (!ImGui::ItemAdd(bb, id))
			{
				return;
			}

			// Internal context information.
			TimelineGuiCtxInternal& ctxi = GetInternalCtx(ctx);

			ImVec2 bbSize = bb.GetSize();

			ImGuiStyle& style = ImGui::GetStyle();
			ImGuiIO& io = ImGui::GetIO();


			/* Draw scrubber GUI. */

			// Compute the size of a timestamp string.
			std::string ptsString("00:00:00:000");
			// Scale the string size by the actual space in the timeline scrubber.
			float32 ptsFontSize = bbSize.y * 0.275f;
			ImVec2 ptsStringSize = ImGuiEx::ScaleTextSize(ptsString, { 0.0f, ptsFontSize });

			// Calculate the minimum and maximum horizontal distance between two timestamps.
			float32 minPtsDistance = ptsStringSize.x * 0.125f;
			float32 maxPtsDistance = ptsStringSize.x * 0.225f;

			/* Slots rendering. */

			// Calculate rendering values.
			int32 linePixelDistance = CalculateLineDistance(ctxi.scrollBarWidth, ctxi.scrollBarMaxWidth, minPtsDistance, maxPtsDistance, bbSize.x / 512.0f);

			int32 linePixelOffset = int32(ctxi.scrollBarOffset) % linePixelDistance;
			int32 lineIndexOffset = int32(ctxi.scrollBarOffset) / linePixelDistance;
			int32 nbLines = ((int32)bbSize.x - linePixelOffset) / linePixelDistance;

			ImU32 lineColor = ImGui::GetColorU32(ImGuiCol_PlotLines);

			// Render the lines.
			for (int32 i = 0; i < nbLines; i++)
			{
				int32 lineIndex = lineIndexOffset + i;

				float32 lineHeight =
					(lineIndex % 10 == 0) ? bbSize.y * 0.60f :
					(lineIndex % 5 == 0) ? bbSize.y * 0.425f :
					bbSize.y * 0.25f;

				// Line starting coordinates.
				float32 lx = bb.Min.x + (float32)linePixelOffset + (float32)i * linePixelDistance;
				float32 ly = bb.Min.y + bbSize.y;

				drawlist->AddLine({ lx ,ly }, { lx, ly - lineHeight }, lineColor);
			}


			/* Timestamp rendering. */

			// Retrieve the total number of milliseconds visible in the timeline.
			float32 nbVisibleMilliseconds = GetVisibleMilliseconds(ctx);
			float32 msPerPixel = nbVisibleMilliseconds / bbSize.x;

			int32 ptsOffset = GetPresentatonTimeOffset(ctx);

			ImU32 textColor = ImGui::GetColorU32(ImGuiCol_Text);

			for (int32 i = 0; i < nbLines; i++)
			{

				int32 lineIndex = lineIndexOffset + i;
				
				// Ignore any lines that are not a multiple of 10.
				if (lineIndex % 10) continue;

				// Construct the correct timestamp for the line.
				int32 ms = ptsOffset + (linePixelOffset + i * linePixelDistance) * msPerPixel;
				
				ptsString = PTSFormatUtils::MillisecondsToString((uint64)ms);

				// Add text to the draw list.
				float32 textPosX =  bb.Min.x + linePixelOffset + i * linePixelDistance - ptsStringSize.x / 2.0f + 1.0f * OpenComm::Window().m_ContentScaleX;
				float32 textPosY = bb.Min.y + 1.0f * OpenComm::Window().m_ContentScaleY;

				drawlist->AddText(io.Fonts->Fonts[0], ptsFontSize, ImVec2(textPosX, textPosY), textColor, ptsString.c_str());
			}

			// Draw a vertical line to indicate the current pts.
			if (ctx.pts >= ptsOffset && ctx.pts <= ptsOffset + nbVisibleMilliseconds)
			{
				// Compute the position for the line.
				float32 xpos = bb.Min.x + (ctx.pts - ptsOffset) / msPerPixel;

				drawlist->AddLine(ImVec2(xpos, bb.Min.y), ImVec2(xpos, bb.Max.y), 0xFF0000FF, 1.0 * OpenComm::Window().m_ContentScaleX);
			}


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

				//ImGui::MarkItemEdited(id);
				ImGui::SetActiveID(id, ImGui::GetCurrentWindow());

				// Call the correct callback function.
				released ? onScrubbingEnd(mpts) : onScrubbing(mpts);
			}
		}

		int32 ScrubberLayer::CalculateLineDistance(float32 scrollBarWidth, float32 contentWidth, float32 dmin, float32 dmax, float32 cycles)
		{

			float32 u = ImClamp(scrollBarWidth / contentWidth, 0.0f, 1.0f);
			float32 x = (u * cycles);
			float32 t = x - floor(x);

#if 1
			// Linear spacing.
			int32 spacing = int32(dmin + t * (dmax - dmin));
#else
			// Geometric spacing?
			int32 spacing = int32(dmin + pow(dmax / dmin, t));
#endif

			return spacing;
		}



	}; // End of namespace ImGuiEx.

}; // End of namespace app.
