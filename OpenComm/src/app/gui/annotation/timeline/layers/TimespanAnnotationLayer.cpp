#include "TimespanAnnotationLayer.h"

#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>

#include "OpenComm.h"
#include "app/gui/RoundedRect.h"
#include "app/utilities/PTSFormatUtils.h"


namespace app
{

	namespace ImGuiEx
	{
		TimespanAnnotationLayer::TimespanAnnotationLayer(TimeSpanAnnotationLayerParams params)
			: params(params)
		{

		}

		void TimespanAnnotationLayer::DrawGuiInternal(ImDrawList* drawlist, TimelineGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, uint64 offset)
		{
			ImGuiStyle& style = ImGui::GetStyle();
			ImGuiIO& io = ImGui::GetIO();

			float32 contentScaleX = OpenComm::GetWindow().m_ContentScaleX;

			TimelineGuiCtxInternal& ctxi = GetInternalCtx(ctx);

			// Retrieve visible area in ms of visible gui area.
			int32 msOffset = GetPresentatonTimeOffset(ctx, ctxi.scrollBarMaxWidth);
			int32 msVisible = GetVisibleMilliseconds(ctx, ctxi.scrollBarMaxWidth);

			// Compute the number of milliseconds per pixel.
			float32 msPerPixel = (float32)msVisible / bb.GetWidth();

			// Go over each of the annotations and draw when they are in view.
			for (const TimespanAnnotation& annotation : *params.annotations)
			{
				// Create general purpose ImGuiID for registering annotations.
				ImGuiID id = annotation.id;
				ImGuiID idRightHandle = id + ImGui::GetID("##timespan_annotation_right");
				ImGuiID idLeftHandle = id + ImGui::GetID("##timespan_annotation_left");

				// Only check to skip if the user is not currently interacting with it.
				if (ImGui::GetActiveID() != id)
				{
					// All future annotations are out of view.
					if (annotation.start > (msOffset + msVisible))
						break;
					// Annotation is not in view, next one might be.
					if (annotation.end < msOffset)
						continue;
				}

				// Annotation is (partially) in sight, draw to screen.
				float32 pxstart = bb.Min.x + ((int32)annotation.start - msOffset) / msPerPixel;
				float32 pxend = pxstart + int32(annotation.end - annotation.start) / msPerPixel;

				// Construct bounding box for ful annotation and handles.
				float32 handleWidth = 5.0f * contentScaleX;
				ImRect abb(ImVec2(pxstart, bb.Min.y), ImVec2(pxend, bb.Max.y));
				ImRect lhbb(ImVec2(pxstart, bb.Min.y), ImVec2(pxstart + handleWidth, bb.Max.y));
				ImRect rhbb(ImVec2(pxend - handleWidth, bb.Min.y), ImVec2(pxend, bb.Max.y));


				// Register annotation with ImGui.
				ImGui::ItemAdd(abb, id);
				ImGui::ItemAdd(rhbb, idRightHandle);
				ImGui::ItemAdd(lhbb, idLeftHandle);

				ImGuiButtonFlags flags = ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_PressedOnClickReleaseAnywhere;

				bool hoveredLeft = false, heldLeft = false;
				bool hoveredRight = false, heldRight = false;
				bool pressedLeft = ImGui::ButtonBehavior(lhbb, idLeftHandle, &hoveredLeft, &heldLeft, flags);
				bool pressedRight = ImGui::ButtonBehavior(rhbb, idRightHandle, &hoveredRight, &heldRight, flags);

				bool hovered, held;
				bool pressed = ImGui::ButtonBehavior(abb, id, &hovered, &held, flags);

				bool heldAccum = held || heldLeft || heldRight;


				// Draw overlay rectangle.
				ImU32 color = held ? ImGui::GetColorU32(ImGuiCol_TextDisabled, 0.25f) :
					hovered ? ImGui::GetColorU32(ImGuiCol_Button) :
					ImGui::GetColorU32(ImGuiCol_TextDisabled, 1.0f);

				drawlist->AddRectFilled(abb.Min, abb.Max, color, style.FrameRounding);

				// Handle selection highlighting and user interaction.
				ObjectIdentifier identifier{ annotation.id, actorID };
				auto it = std::lower_bound(
					params.selected->begin(),
					params.selected->end(),
					identifier,
					[](const ObjectIdentifier& a, const ObjectIdentifier& b) { return a.id < b.id; });

				bool selected = (it != params.selected->end()) && (it->id == identifier.id);

				// Draw outline.
				if (selected)
				{
					drawlist->AddRect(abb.Min, abb.Max, 0xFFFFFFFF, style.FrameRounding, 0, OpenComm::GetWindow().m_ContentScaleX);
				}


				// Draw left handle.
				if ((abb.Contains(io.MousePos) && !ImGui::IsAnyItemActive()) || ImGui::GetActiveID() == idLeftHandle)
				{


					ImU32 colLeft = heldLeft ? ImGui::GetColorU32(ImGuiCol_ResizeGripActive) :
						hoveredLeft ? ImGui::GetColorU32(ImGuiCol_ResizeGripActive) :
						ImGui::GetColorU32(ImGuiCol_ResizeGripHovered);

					DrawRoundedRectEdges(abb.Min, abb.Max, style.FrameRounding, colLeft, handleWidth, DrawRoundedRectFlags::Left, drawlist);


					// Handle resizing left.
					if (pressedLeft || heldLeft)
						//if (leftShftDown && (pressedLeft || heldLeft))
					{

						// Determine new start of segment based on mouse position.
						int64 start = msOffset + (io.MousePos.x - bb.Min.x) * msPerPixel;

						// Start may never exceed end of segment.
						start = ImMin(start, annotation.end - int64(handleWidth * msPerPixel));

						// Call the appropriate callback function.
						pressedLeft ?
							params.onAnnotationChangeEnd({ annotation.id, actorID }, start, annotation.end) :
							params.onAnnotationChange({ annotation.id, actorID }, start, annotation.end);


						ImGui::SetActiveID(idLeftHandle, ImGui::GetCurrentWindow());
					}

				}

				// Draw right handle.
				if ((abb.Contains(io.MousePos) && !ImGui::IsAnyItemActive()) || ImGui::GetActiveID() == idRightHandle)
				{

					ImU32 colRight = heldRight ? ImGui::GetColorU32(ImGuiCol_ResizeGripActive) :
						hoveredRight ? ImGui::GetColorU32(ImGuiCol_ResizeGripActive) :
						ImGui::GetColorU32(ImGuiCol_ResizeGripHovered);

					DrawRoundedRectEdges(abb.Min, abb.Max, style.FrameRounding, colRight, handleWidth, DrawRoundedRectFlags::Right, drawlist);


					// Handle resizing right.
					if (pressedRight || heldRight)
						//if (leftShftDown && (pressedRight || heldRight))
					{

						// Determine new end of segment based on mouse position.
						int64 end = msOffset + (io.MousePos.x - bb.Min.x) * msPerPixel;

						// End may never exceed start of segment.
						end = ImMax(end, annotation.start + int64(handleWidth * msPerPixel));

						// Call the appropriate callback function.
						pressedRight ? params.onAnnotationChangeEnd({ annotation.id, actorID }, annotation.start, end) :
							params.onAnnotationChange({ annotation.id, actorID }, annotation.start, end);

						ImGui::SetActiveID(idRightHandle, ImGui::GetCurrentWindow());
					}
				}

				// Whenever the user hovers an annotation, display the description in the annotation region.
				if (!heldAccum && hovered && !annotation.data.description.empty())
				{
					ImVec2 minText = ImMax(abb.Min + style.FramePadding, bb.Min);
					ImVec2 maxText = ImMin(abb.Max - style.FramePadding, bb.Max);
					ImRect textRect(minText, maxText);


					drawlist->PushClipRect(minText, maxText);

					// Center text on screen.
					ImVec2 textSize = ImGui::CalcTextSize(annotation.data.description.c_str(), 0, false, textRect.GetWidth());

					float32 mx = minText.x + (textRect.GetWidth() - textSize.x) * 0.5f;
					float32 my = ImMax(minText.y, minText.y + (textRect.GetHeight() - textSize.y) * 0.5f);

					ImFont* font = ImGui::GetIO().Fonts->Fonts[0];
					float32 fontsize = ImGui::GetFontSize();

					drawlist->AddText(font, fontsize, ImVec2(mx, my), ImGui::GetColorU32(ImGuiCol_Text), annotation.data.description.c_str(), 0, textRect.GetWidth());


					drawlist->PopClipRect();
				}
				// Display the label in top left corner.
				else if (!heldAccum && !hovered && !annotation.data.label.empty())
				{
					ImVec2 minText = ImMax(abb.Min + style.FramePadding * 2.0f, bb.Min);
					ImVec2 maxText = ImMin(abb.Max - style.FramePadding * 2.0f, bb.Max);
					ImRect textRect(minText, maxText);


					drawlist->PushClipRect(minText, maxText);

					// Center text on screen.
					ImVec2 textSize = ImGui::CalcTextSize(annotation.data.label.c_str(), 0, false, textRect.GetWidth());

					float32 mx = ImMax(minText.x, abb.Min.x + style.FramePadding.x * 2.0f);
					float32 my = minText.y;// ImMax(minText.y, minText.y + (textRect.GetHeight() - textSize.y) * 0.5f);

					ImVec2 textPos(mx, my);

					ImFont* font = ImGui::GetIO().Fonts->Fonts[0];
					float32 fontsize = ImGui::GetFontSize();

					drawlist->AddRectFilled(textPos - style.FramePadding, textPos + textSize + style.FramePadding, ImGui::GetColorU32(ImGuiCol_FrameBg), style.FrameRounding);
					drawlist->AddText(font, fontsize, textPos, ImGui::GetColorU32(ImGuiCol_Text), annotation.data.label.c_str(), 0, textRect.GetWidth());


					drawlist->PopClipRect();
				}


				// Select item on click without movement. 
				// Finish movement if user moved while held.
				if (pressed)
				{
					// Call the appropriate callback.
					if (onHeldMoved)
					{
						// Determine offset in ms.
						int64 dx = io.MouseDelta.x * msPerPixel;
						params.onAnnotationChangeEnd({ annotation.id, actorID }, annotation.start + dx, annotation.end + dx);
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
					int64 dx = io.MouseDelta.x * msPerPixel;

					// User moved the item.
					if (dx != 0)
					{
						onHeldMoved = true;

						// Call the appropriate callback function.
						params.onAnnotationChange({ annotation.id, actorID }, annotation.start + dx, annotation.end + dx);
						ImGui::SetActiveID(id, ImGui::GetCurrentWindow());
					}
				}


				// Draw timings for handles.
				string msLeftString = PTSFormatUtils::MillisecondsToString(annotation.start);
				ImVec2 leftStringSize = ImGui::CalcTextSize(msLeftString.c_str());

				string msRightString = PTSFormatUtils::MillisecondsToString(annotation.end);
				ImVec2 rightStringSize = ImGui::CalcTextSize(msRightString.c_str());

				ImVec2 posLeftText
				(
					ImClamp
					(
						lhbb.Max.x + style.FramePadding.x,
						bb.Min.x + style.FramePadding.x,
						bb.Max.x - style.FramePadding.x - leftStringSize.x
					),
					lhbb.Min.y
				);

				ImVec2 posRightText
				{
					ImClamp
					(
						rhbb.Min.x - rightStringSize.x - style.FramePadding.x,
						bb.Min.x + style.FramePadding.x,
						bb.Max.x - style.FramePadding.x - rightStringSize.x
					),
					lhbb.Min.y
				};

				if (held || heldLeft)
				{

					// Add background if only left was being held.
					if (heldLeft)
					{
						drawlist->AddRectFilled(posLeftText, posLeftText + leftStringSize, ImGui::GetColorU32(ImGuiCol_ButtonActive), style.FrameRounding);
					}

					drawlist->AddText(posLeftText, ImGui::GetColorU32(ImGuiCol_Text), msLeftString.c_str());
				}

				if (held || heldRight)
				{
					// Check if overlap with left handle.
					if (held || heldLeft)
					{
						// On overlap, adjust y-position of right text.
						if ((posLeftText.x + leftStringSize.x + style.FramePadding.x + style.ItemSpacing.x) > posRightText.x - 20.0f)
						{
							posRightText.y += leftStringSize.y + style.FramePadding.y + style.ItemSpacing.y;
						}
					}

					// Add background if only right was being held.
					if (heldRight)
					{
						drawlist->AddRectFilled(posRightText, posRightText + rightStringSize, ImGui::GetColorU32(ImGuiCol_ButtonActive), style.FrameRounding);
					}

					drawlist->AddText(posRightText, ImGui::GetColorU32(ImGuiCol_Text), msRightString.c_str());
				}


			} // End of iterating over annotations.

		}


	}; // End of namespace ImGuiEx.

}; // End of namespace app.