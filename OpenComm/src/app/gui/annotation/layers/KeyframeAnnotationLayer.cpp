#include "KeyframeAnnotationLayer.h"

#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>

#include "OpenComm.h"
#include "app/gui/RoundedRect.h"
#include "app/utilities/PTSFormatUtils.h"


namespace app
{

	namespace ImGuiEx
	{
		KeyframeAnnotationLayer::KeyframeAnnotationLayer(KeyframeAnnotationLayerParams params)
			: params(params)
		{

		}

		void KeyframeAnnotationLayer::DrawGuiInternal(ImDrawList* drawlist, AnnotationGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, uint64 offset)
		{
			ImGuiStyle& style = ImGui::GetStyle();
			ImGuiIO& io = ImGui::GetIO();

			float32 contentScaleX = OpenComm::GetWindow().m_ContentScaleX;

			AnnotationGuiCtxInternal& ctxi = GetInternalCtx(ctx);

			// Retrieve visible area in ms of visible gui area.
			int32 msOffset = GetPresentatonTimeOffset(ctx, ctxi.scrollBarMaxWidth);
			int32 msVisible = GetVisibleMilliseconds(ctx, ctxi.scrollBarMaxWidth);

			// Compute the number of milliseconds per pixel.
			float32 msPerPixel = (float32)msVisible / bb.GetWidth();

			// Go over each of the annotations and draw when they are in view.
			for (const KeyframeAnnotation& annotation : *params.annotations)
			{
				// Create general purpose ImGuiID for registering annotations.
				ImGuiID id = annotation.id;


				 // All future annotations are out of view.
				if (annotation.timestamp > (msOffset + msVisible))
					break;
				 // Annotation is not in view, next one might be.
				if (annotation.timestamp < msOffset)
					continue;

				// Annotation is on screen.
				float32 px = bb.Min.x + ((int32)annotation.timestamp - msOffset) / msPerPixel;

				// Construct 
				float32 width = 2.0f * contentScaleX;
				ImRect abb(ImVec2(px, bb.Min.y), ImVec2(px + width, bb.Max.y));

				// Register annotation with ImGui.
				ImGui::ItemAdd(abb, id);


				ImGuiButtonFlags flags = ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_PressedOnClickReleaseAnywhere;
				bool hovered, held;
				bool pressed = ImGui::ButtonBehavior(abb, id, &hovered, &held, flags);

				// Overlay color.
				ImU32 color = held ? ImGui::GetColorU32(ImGuiCol_ButtonActive) :
					hovered ? ImGui::GetColorU32(ImGuiCol_PlotHistogram) :
					ImGui::GetColorU32(ImGuiCol_PlotHistogram);

				drawlist->AddRectFilled(abb.Min, abb.Max, color, style.FrameRounding);


				// Whenever the user hovers an annotation display the label next to the annotation.
				if (!held && hovered && !annotation.data.description.empty())
				{
					ImVec2 textsize = ImGui::CalcTextSize(annotation.data.label.c_str());
					ImVec2 pos
					(
						ImClamp(abb.Max.x + style.FramePadding.x + style.ItemSpacing.x, 0.0f, bb.Max.x - textsize.x - style.FramePadding.x),
						abb.Min.y
					);


					drawlist->AddText(pos, ImGui::GetColorU32(ImGuiCol_Text), annotation.data.label.c_str());
				}

				// Handle moving annotation.
				if (held)
				{
					// Determine offset in ms.
					uint64 timestamp = msOffset + (io.MousePos.x - bb.Min.x) * msPerPixel;
					// Call callback function.
					params.onAnnotationChange({ annotation.id, actorID }, timestamp);

					// Draw the timings for the handle.
					string timeString = PTSFormatUtils::MillisecondsToString(timestamp);
					ImVec2 textsize = ImGui::CalcTextSize(timeString.c_str());

					ImVec2 pos
					(
						ImClamp(abb.Max.x + style.FramePadding.x + style.ItemSpacing.x, 0.0f, bb.Max.x - textsize.x - style.FramePadding.x),
						abb.Min.y
					);
					drawlist->AddText(pos, ImGui::GetColorU32(ImGuiCol_Text), timeString.c_str());

					// Set id active. 
					ImGui::SetActiveID(id, ImGui::GetCurrentWindow());
				}



			} // End of iterating over annotations.

		}


	}; // End of namespace ImGuiEx.

}; // End of namespace app.