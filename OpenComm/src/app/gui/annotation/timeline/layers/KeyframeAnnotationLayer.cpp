#include "KeyframeAnnotationLayer.h"

#include <algorithm>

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

		void KeyframeAnnotationLayer::DrawGuiInternal(ImDrawList* drawlist, TimelineGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, uint64 offset)
		{
			ImGuiStyle& style = ImGui::GetStyle();
			ImGuiIO& io = ImGui::GetIO();

			float32 contentScaleX = OpenComm::GetWindow().m_ContentScaleX;

			TimelineGuiCtxInternal& ctxi = GetInternalCtx(ctx);

			// Retrieve visible area in ms of visible gui area.
			int32 msOffset = GetPresentatonTimeOffset(ctx, ctxi.scrollBarMaxWidth) + offset;
			int32 msVisible = GetVisibleMilliseconds(ctx, ctxi.scrollBarMaxWidth);

			// Compute the number of milliseconds per pixel.
			float32 msPerPixel = (float32)msVisible / bb.GetWidth();

			// Go over each of the annotations and draw when they are in view.
			for (const KeyframeAnnotation& annotation : *params.annotations)
			{
				// Create general purpose ImGuiID for registering annotations.
				ImGuiID id = annotation.id;


				// Only check to skip the keyframe if the user is not currently interacting with it.
				if (ImGui::GetActiveID() != id)
				{
					// All future annotations are out of view.
					if (annotation.timestamp > (msOffset + msVisible))
						break;
					// Annotation is not in view, next one might be.
					if (annotation.timestamp < msOffset)
						continue;
				}

				// Annotation is on screen.
				float32 px = bb.Min.x + ((int32)annotation.timestamp - msOffset) / msPerPixel;

				// Construct 
				float32 width = 3.0f * contentScaleX;
				ImRect abb(ImVec2(px, bb.Min.y), ImVec2(px + width, bb.Max.y));

				// Create a little bit bigger interaction bounding box for easier clickking on keyframe.
				ImRect ibb(ImVec2(abb.Min.x - 3.0f * contentScaleX, abb.Min.y), ImVec2(abb.Max.x + 3.0f * contentScaleX, abb.Max.y));

				// Compute label size and position. Also used for clicking on the keyframe.
				ImVec2 textSize = ImGui::CalcTextSize(annotation.data.label.c_str());
				ImVec2 textPos
				(
					ImClamp(abb.Max.x + style.FramePadding.x + style.ItemSpacing.x, 0.0f, bb.Max.x - textSize.x - style.FramePadding.x),
					abb.Min.y + style.FramePadding.y * 2.0f
				);

				ImRect tbb(textPos, textPos + textSize);

				// Register annotation with ImGui.
				ImGui::ItemAdd(ibb, id);
				ImGui::ItemAdd(tbb, id);


				// Handle input for keyframe or label.
				ImGuiButtonFlags flags = ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_PressedOnClickReleaseAnywhere;
				bool hovered, held;
				bool pressed = ImGui::ButtonBehavior(ibb, id, &hovered, &held, flags);

				bool txtHovered, txtHeld;
				bool txtPressed = ImGui::ButtonBehavior(tbb, id, &txtHovered, &txtHeld, flags);

				// Add booleans together for handling interaction.
				hovered = hovered || txtHovered;
				held = held || txtHeld;
				pressed = pressed || txtPressed;

				// Handle selection highlighting and user interaction.
				ObjectIdentifier identifier{ annotation.id, actorID };
				auto it = std::lower_bound(
					params.selected->begin(),
					params.selected->end(),
					identifier,
					[](const ObjectIdentifier& a, const ObjectIdentifier& b) { return a.id < b.id; });

				bool selected = (it != params.selected->end()) && (it->id == identifier.id);

				// Overlay color.
				ImU32 color = (held || selected) ? ImGui::GetColorU32(ImGuiCol_ButtonActive) :
					hovered ? ImGui::GetColorU32(ImGuiCol_PlotLinesHovered) :
					ImGui::GetColorU32(ImGuiCol_PlotLines);

				ImU32 textColor = held ? ImGui::GetColorU32(ImGuiCol_ButtonActive) :
					hovered ? ImGui::GetColorU32(ImGuiCol_PlotHistogramHovered) :
					ImGui::GetColorU32(ImGuiCol_Text);

				drawlist->AddRectFilled(abb.Min, abb.Max, color, style.FrameRounding);

				// Draw outline.
				if (selected && !held)
				{
					drawlist->AddRect(abb.Min - ImVec2(style.FramePadding.x, 0.0f), abb.Max + ImVec2(style.FramePadding.x, 0.0f), 0xFFFFFFFF, 0, style.FramePadding.x);
				}

				// Whenever the user hovers an annotation display the label next to the annotation.
				if (!held && (hovered || true) && !annotation.data.label.empty())
				{
					drawlist->AddRectFilled(textPos - style.FramePadding, textPos + textSize + style.FramePadding, ImGui::GetColorU32(ImGuiCol_FrameBg), style.FrameRounding);
					drawlist->AddText(textPos, textColor, annotation.data.label.c_str());
				}


				// Select item on click without movement. 
				// Finish movement if user moved while held.
				if (pressed)
				{
					// Call the appropriate callback.
					if (onHeldMoved)
					{
						// Determine offset in ms.
						int64 timestamp = msOffset + (io.MousePos.x - bb.Min.x) * msPerPixel;
						params.onAnnotationChangeEnd({ annotation.id, actorID }, timestamp);
					}
					else
					{
						params.onSelect({ annotation.id, actorID });
					}

					// Reset moved state.
					onHeldMoved = false;
					ImGui::SetActiveID(id, ImGui::GetCurrentWindow());
				}
				// Move annotation on held down and moving.
				else if (held)
				{
					drawlist->AddRect(abb.Min, abb.Max, ImGui::GetColorU32(ImGuiCol_Text), style.FrameRounding);

					// Determine offset in ms.
					int64 timestamp = msOffset + (io.MousePos.x - bb.Min.x) * msPerPixel;

					// User moved the item.					
					if (onHeldMoved || ImAbs(io.MouseDelta.x) > io.MouseDoubleClickMaxDist)
					{
						onHeldMoved = true;

						// Call the appropriate callback function.
						params.onAnnotationChange({ annotation.id, actorID }, timestamp);
						ImGui::SetActiveID(id, ImGui::GetCurrentWindow());
					}

					// Draw the timings for the handle.
					string timeString = PTSFormatUtils::MillisecondsToString(timestamp);
					ImVec2 textsize = ImGui::CalcTextSize(timeString.c_str());

					ImVec2 pos
					(
						ImClamp(abb.Max.x + style.FramePadding.x + style.ItemSpacing.x, 0.0f, bb.Max.x - textsize.x - style.FramePadding.x),
						abb.Min.y
					);
					drawlist->AddRectFilled(pos, pos + textsize, ImGui::GetColorU32(ImGuiCol_ButtonActive), style.FrameRounding);
					drawlist->AddText(pos, ImGui::GetColorU32(ImGuiCol_Text), timeString.c_str());

				}

			} // End of iterating over annotations.

		}


	}; // End of namespace ImGuiEx.

}; // End of namespace app.