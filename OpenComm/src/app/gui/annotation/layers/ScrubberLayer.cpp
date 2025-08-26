#include "ScrubberLayer.h"
#include "app/utilities/GuiTextScaleUtils.h"

namespace app
{

	namespace ImGuiEx
	{

		ScrubberLayer::ScrubberLayer(std::function<void(uint64)> onScrubbing, std::function<void(uint64)> onScrubbingEnd)
			: onScrubbing(onScrubbing), onScrubbingEnd(onScrubbingEnd)
		{
		}


		void ScrubberLayer::DrawGui(ImDrawList* drawlist, AnnotationGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID)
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
			AnnotationGuiCtxInternal& ctxi = GetInternalCtx(ctx);


			// ButtonBehavior drives hover/held/pressed and active ID
			bool hovered = false, held = false;
			const ImGuiButtonFlags flags = ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_PressedOnClickReleaseAnywhere;
			const bool released = ImGui::ButtonBehavior(bb, id, &hovered, &held, flags);


			// Handle user-input.
			ImGuiIO& io = ImGui::GetIO();

			// TODO: remove.
			// Mock scroll bar resizing.
			if (held)
			{
				ctxi.scrollBarWidth += io.MouseDelta.x;
			}


			// Draw scrubber GUI.
			ImGuiStyle& style = ImGui::GetStyle();

			ImVec2 bbSize = bb.GetSize();

			// Add background rectangle.
			drawlist->AddRectFilled(bb.Min, bb.Max, ImGui::GetColorU32(ImGuiCol_FrameBg), style.FrameRounding);


			// Compute the size of a timestamp string.
			std::string ptsString("00:00:00:000");
			// Scale the string size by the actual space in the timeline scrubber.
			ImVec2 ptsStringSize = ImGuiEx::ScaleTextSize(ptsString, { 0.0f, bb.GetHeight() * 0.35f });
			//ImVec2 ptsStringSize = ImGui::CalcTextSize(ptsString.c_str());
			//ptsStringSize *= (bb.GetHeight() * 0.35f / ptsStringSize.y);

			// Calculate the minimum and maximum horizontal distance between two timestamps.
			float32 minPtsDistance = ptsStringSize.x * 0.125f;
			float32 maxPtsDistance = ptsStringSize.x * 0.225f;

			/* Slots rendering. */

			// Calculate rendering values.
			int32 linePixelDistance = CalculateLineDistance(ctxi.scrollBarWidth, bbSize.x, minPtsDistance, maxPtsDistance, bbSize.x / 512.0f);
			int32 linePixelOffset = (int32)ctxi.scrollBarOffset % linePixelDistance;
			int32 lineIndexOffset = (int32)ctxi.scrollBarOffset / linePixelDistance;
			int32 nbLines = ((int32)bbSize.x - linePixelOffset) / linePixelDistance;

			ImU32 lineColor =
				(hovered || held) ? ImGui::GetColorU32(ImGuiCol_PlotLinesHovered) :
				ImGui::GetColorU32(ImGuiCol_PlotLines);

			// Render the lines.
			for (int32 i = 0; i < nbLines; i++)
			{
				int32 lineIndex = lineIndexOffset + i;

				float32 lineHeight =
					(lineIndex % 10 == 0) ? bbSize.y * 0.35f :
					(lineIndex % 5 == 0) ? bbSize.y * 0.175 :
					bbSize.y * 0.25f;

				// Line starting coordinates.
				float32 lx = bb.Min.x + (float32)linePixelOffset + (float32)i * linePixelDistance;
				float32 ly = bb.Min.y + bbSize.y;

				drawlist->AddLine({ lx ,ly }, { lx, ly - lineHeight }, lineColor);
			}



			// Retrieve the total number of milliseconds visible in the timeline.
			float32 nbVisibleMilliseconds = GetVisibleMilliseconds(ctx, bb.GetWidth());

		}


		bool ScrubberLayer::OnInteraction(AnnotationGuiCtx& ctx)
		{
			return false;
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
