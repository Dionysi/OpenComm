#include "AnnotationOverlayLayer.h"

#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>

#include "OpenComm.h"
#include "app/gui/RoundedRect.h"
#include "app/utilities/PTSFormatUtils.h"
#include "AddAnnotationLayer.h"

namespace app
{

	namespace ImGuiEx
	{

		// Internal static data for handling inter-layer interactions.
		std::map<uint32, std::vector<uint32>> AnnotationOverlayLayer::s_BulkSelection{};
		bool AnnotationOverlayLayer::s_BulkSelecting = false;
		ImVec2 AnnotationOverlayLayer::s_SelectStart{};
		ImVec2 AnnotationOverlayLayer::s_SelectEnd{};


		AnnotationOverlayLayer::AnnotationOverlayLayer(AnnotationOverlayLayerParams params)
			: params(params)
		{
		}

		void AnnotationOverlayLayer::DrawGuiInternal(ImDrawList* drawlist, TimelineGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, int64 offset)
		{
			ImGuiStyle& style = ImGui::GetStyle();
			ImGuiIO& io = ImGui::GetIO();
			ImGuiID id = ImGui::GetCurrentWindow()->ID;

			float32 contentScaleX = OpenComm::Window().m_ContentScaleX;

			TimelineGuiCtxInternal& ctxi = GetInternalCtx(ctx);

			// Retrieve visible area in ms of visible gui area.
			int32 msOffset = GetPresentatonTimeOffset(ctx) + offset;
			int32 msVisible = GetVisibleMilliseconds(ctx);

			// Compute the number of milliseconds per pixel.
			float32 msPerPixel = (float32)msVisible / bb.GetWidth();

			// Draw the annotations. Always draw keyframes on top.
			ImDrawListSplitter splitter;
			splitter.Split(drawlist, 2);
			splitter.SetCurrentChannel(drawlist, 1);

			for (const Annotation& annotation : *params.annotations)
			{
				// Create general purpose ImGuiID for registering annotations.
				ImGuiID id = annotation.id;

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

				// Draw annotation as keyframe.
				if (annotation.start == annotation.end)
				{
					DrawKeyframeAnnotation(annotation, drawlist, ctx, bb, layerIndex, actorID, offset);
				}
			}

			splitter.SetCurrentChannel(drawlist, 0);
			for (const Annotation& annotation : *params.annotations)
			{
				// Create general purpose ImGuiID for registering annotations.
				ImGuiID id = annotation.id;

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

				// Draw annotation as timespan.
				if (annotation.start != annotation.end)
				{
					DrawTimespanAnnotation(annotation, drawlist, ctx, bb, layerIndex, actorID, offset);
				}
			}

			splitter.Merge(drawlist);


			// Add annotations to selection.
			UpdateBulkSelection(actorID, msPerPixel, msOffset, bb);

			// Handle user selection for bulk selection interactions.
			HandleBulkSelection(id, bb);

			// Draw rectangle.
			if (s_BulkSelecting)
			{
				
				ImVec2 min = ImMin(s_SelectStart, s_SelectEnd);
				ImVec2 max = ImMax(s_SelectStart, s_SelectEnd);
				ImU32 color = ImGui::GetColorU32(ImGuiCol_TextDisabled, 0.75f);

				drawlist->AddRectFilled(min, max, color, style.FrameRounding);
				drawlist->AddRect(min, max, 0xFFFFFFFF, style.FrameRounding, ImDrawFlags_None, 2.0f);
			}
		}


		void AnnotationOverlayLayer::DrawTimespanAnnotation(const Annotation& annotation, ImDrawList* drawlist, TimelineGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, int64 offset)
		{
			ImGuiStyle& style = ImGui::GetStyle();
			ImGuiIO& io = ImGui::GetIO();

			float32 contentScaleX = OpenComm::Window().m_ContentScaleX;

			TimelineGuiCtxInternal& ctxi = GetInternalCtx(ctx);

			// Retrieve visible area in ms of visible gui area.
			int32 msOffset = GetPresentatonTimeOffset(ctx) + offset;
			int32 msVisible = GetVisibleMilliseconds(ctx);

			// Compute the number of milliseconds per pixel.
			float32 msPerPixel = (float32)msVisible / bb.GetWidth();

			// Create general purpose ImGuiID for registering annotations.
			ImGuiID id = annotation.id;
			ImGuiID idRightHandle = id + ImGui::GetID("##timespan_annotation_right");
			ImGuiID idLeftHandle = id + ImGui::GetID("##timespan_annotation_left");

			// Annotation is (partially) in sight, draw to screen.
			float32 pxstart = bb.Min.x + ((int32)annotation.start - msOffset) / msPerPixel;
			float32 pxend = pxstart + int32(annotation.end - annotation.start) / msPerPixel;

			// Construct bounding box for ful annotation and handles.
			float32 handleWidth = 3.0f * contentScaleX;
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
			ImU32 color = ImGui::GetColorU32(params.labelColors->at(annotation.label),
				held ? 0.25f :
				hovered ? 0.75f :
				0.75f);

			//ImU32 color = held ? ImGui::GetColorU32(ImGuiCol_TextDisabled, 0.25f) :
			//	hovered ? ImGui::GetColorU32(ImGuiCol_Button, 0.75f) :
			//	ImGui::GetColorU32(ImGuiCol_TextDisabled, 0.75f);

			drawlist->AddRectFilled(abb.Min, abb.Max, color, style.FrameRounding);

			// Handle selection highlighting and user interaction.
			ObjectIdentifier identifier{ annotation.id, actorID };
			auto it = std::find_if(
				params.selected->begin(),
				params.selected->end(),
				[&](const ObjectIdentifier other)
				{
					return other.id == identifier.id;
				}
			);
			bool selected = (it != params.selected->end()) && (it->id == identifier.id) && (it->actorID == identifier.actorID);

			// Draw outline.
			if (selected)
			{
				drawlist->AddRect(abb.Min, abb.Max, 0xFFFFFFFF, style.FrameRounding, 0, OpenComm::Window().m_ContentScaleX);
			}


			// Draw left handle.
			if ((abb.Contains(io.MousePos) && !ImGui::IsAnyItemActive()) || ImGui::GetActiveID() == idLeftHandle)
			{


				ImU32 colLeft = heldLeft ? ImGui::GetColorU32(ImGuiCol_ResizeGripActive) :
					hoveredLeft ? ImGui::GetColorU32(ImGuiCol_ResizeGripActive) :
					ImGui::GetColorU32(ImGuiCol_ResizeGripHovered);

				DrawRoundedRectEdges(abb.Min, abb.Max, style.FrameRounding, colLeft, handleWidth, DrawRoundedRectFlags::Left, drawlist);
			}

			// Draw right handle.
			if ((abb.Contains(io.MousePos) && !ImGui::IsAnyItemActive()) || ImGui::GetActiveID() == idRightHandle)
			{

				ImU32 colRight = heldRight ? ImGui::GetColorU32(ImGuiCol_ResizeGripActive) :
					hoveredRight ? ImGui::GetColorU32(ImGuiCol_ResizeGripActive) :
					ImGui::GetColorU32(ImGuiCol_ResizeGripHovered);

				DrawRoundedRectEdges(abb.Min, abb.Max, style.FrameRounding, colRight, handleWidth, DrawRoundedRectFlags::Right, drawlist);
			}


			// Handle resizing left.
			if (pressedLeft || heldLeft)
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

			// Handle resizing right.
			if (pressedRight || heldRight)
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

			// Whenever the user hovers an annotation, display the description in the annotation region.
			if (!heldAccum && hovered && !annotation.description.empty())
			{
				ImVec2 minText = ImMax(abb.Min + style.FramePadding, bb.Min);
				ImVec2 maxText = ImMin(abb.Max - style.FramePadding, bb.Max);
				ImRect textRect(minText, maxText);


				drawlist->PushClipRect(minText, maxText);

				// Center text on screen.
				ImVec2 textSize = ImGui::CalcTextSize(annotation.description.c_str(), 0, false, textRect.GetWidth());

				float32 mx = minText.x + (textRect.GetWidth() - textSize.x) * 0.5f;
				float32 my = ImMax(minText.y, minText.y + (textRect.GetHeight() - textSize.y) * 0.5f);

				ImFont* font = ImGui::GetIO().Fonts->Fonts[0];
				float32 fontsize = ImGui::GetFontSize();

				drawlist->AddText(font, fontsize, ImVec2(mx, my), ImGui::GetColorU32(ImGuiCol_Text), annotation.description.c_str(), 0, textRect.GetWidth());


				drawlist->PopClipRect();
				//}
				//// Display the label in top left corner.
				//else if (!heldAccum && !hovered && !annotation.label.empty())
				//{
				ImVec2 minLabelText = ImMax(abb.Min + style.FramePadding * 2.0f, bb.Min);
				ImVec2 maxLabelText = ImMin(abb.Max - style.FramePadding * 2.0f, bb.Max);
				ImRect labelTextRect(minLabelText, maxLabelText);


				//drawlist->PushClipRect(minLabelText, maxLabelText);

				// Center text on screen.
				ImVec2 labelTextSize = ImGui::CalcTextSize(annotation.label.c_str());// , 0, false, labelTextRect.GetWidth());

				float32 lmx = maxLabelText.x + style.FramePadding.x + style.ItemSpacing.x;// ImMax(minLabelText.x, abb.Min.x + style.FramePadding.x * 2.0f);
				float32 lmy = minLabelText.y;// ImMax(minText.y, minText.y + (textRect.GetHeight() - textSize.y) * 0.5f);

				ImVec2 labelTextPos(lmx, lmy);

				//ImFont* font = ImGui::GetIO().Fonts->Fonts[0];
				//float32 fontsize = ImGui::GetFontSize();

				drawlist->AddRectFilled(labelTextPos + style.FramePadding, labelTextPos + labelTextSize + style.FramePadding, color, style.FrameRounding);
				drawlist->AddText(font, fontsize, labelTextPos + style.FramePadding, ImGui::GetColorU32(ImGuiCol_Text), annotation.label.c_str());// , 0, labelTextRect.GetWidth());


				//drawlist->PopClipRect();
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
				if (onHeldMoved || ImAbs(io.MouseDelta.x) > io.MouseDoubleClickMaxDist)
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



		}

		void AnnotationOverlayLayer::DrawKeyframeAnnotation(const Annotation& annotation, ImDrawList* drawlist, TimelineGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID, int64 offset)
		{

			ImGuiStyle& style = ImGui::GetStyle();
			ImGuiIO& io = ImGui::GetIO();

			float32 contentScaleX = OpenComm::Window().m_ContentScaleX;

			TimelineGuiCtxInternal& ctxi = GetInternalCtx(ctx);

			// Retrieve visible area in ms of visible gui area.
			int32 msOffset = GetPresentatonTimeOffset(ctx) + offset;
			int32 msVisible = GetVisibleMilliseconds(ctx);

			// Compute the number of milliseconds per pixel.
			float32 msPerPixel = (float32)msVisible / bb.GetWidth();


			// Create general purpose ImGuiID for registering annotations.
			ImGuiID id = annotation.id;
			ImGuiID textID = ImGui::GetID((string("##keyframe_label_") + std::to_string(annotation.id)).c_str());

			// Annotation is on screen.
			float32 px = bb.Min.x + ((int32)annotation.start - msOffset) / msPerPixel;

			// Construct 
			float32 width = 3.0f * contentScaleX;
			ImRect abb(ImVec2(px, bb.Min.y), ImVec2(px + width, bb.Max.y));

			// Create a little bit bigger interaction bounding box for easier clickking on keyframe.
			ImRect ibb(ImVec2(abb.Min.x - 3.0f * contentScaleX, abb.Min.y), ImVec2(abb.Max.x + 3.0f * contentScaleX, abb.Max.y));

			// Compute label size and position. Also used for clicking on the keyframe.
			ImVec2 textSize = ImGui::CalcTextSize(annotation.label.c_str());
			ImVec2 textPos
			(
				ImClamp(abb.Max.x + style.FramePadding.x + style.ItemSpacing.x, 0.0f, bb.Max.x - textSize.x - style.FramePadding.x),
				abb.Min.y + style.FramePadding.y * 2.0f
			);

			ImRect tbb(textPos, textPos + textSize);

			// Register annotation with ImGui.
			ImGui::ItemAdd(ibb, id);
			// Note to self: this line may cause an error 
			// in handling input, as we set the "id" as the
			// active id on user input.
			ImGui::ItemAdd(tbb, textID);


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

			//// Overlay color.
			//ImU32 color = (held || selected) ? ImGui::GetColorU32(ImGuiCol_ButtonActive) :
			//	hovered ? ImGui::GetColorU32(ImGuiCol_PlotLinesHovered) :
			//	ImGui::GetColorU32(ImGuiCol_PlotLines);

			// Draw overlay rectangle.
			ImU32 color = ImGui::GetColorU32(params.labelColors->at(annotation.label),
				held ? 0.25f :
				hovered ? 0.75f :
				0.75f);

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
			if (!held && (hovered || true) && !annotation.label.empty())
			{
				drawlist->AddRectFilled(textPos - style.FramePadding, textPos + textSize + style.FramePadding, color, style.FrameRounding);
				drawlist->AddText(textPos, textColor, annotation.label.c_str());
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
					params.onAnnotationChangeEnd({ annotation.id, actorID }, timestamp, timestamp);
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
					params.onAnnotationChange({ annotation.id, actorID }, timestamp, timestamp);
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

		}


		void AnnotationOverlayLayer::ResetBulkSelection()
		{
			s_BulkSelection.clear();
			s_BulkSelecting = false;
			s_SelectStart = ImVec2(0.0f, 0.0f);
			s_SelectEnd = ImVec2(0.0f, 0.0f);
		}

		void AnnotationOverlayLayer::UpdateBulkSelection(uint32 actorID, float32 msPerPixel, int64 offset, ImRect bb)
		{

			// Add annotations when bulk selecting.
			if (!s_BulkSelecting) return;

			// Clear the selection for this layer.
			s_BulkSelection[actorID] = {};

			// Check if selection overlaps this layer.
			ImVec2 min = ImMin(s_SelectStart, s_SelectEnd);
			ImVec2 max = ImMax(s_SelectStart, s_SelectEnd);
			ImRect sbb(min, max);

			// Selection did not overlap the current layer.
			if (!sbb.Overlaps(bb))
			{
				return;
			}

			// Compute start and end in milliseconds.
			int64 msStart = ((min.x - bb.Min.x) * msPerPixel) + offset;
			int64 msEnd = ((max.x - bb.Min.x) * msPerPixel) + offset;

			for (const Annotation& annotation : *params.annotations)
			{
				// All future annotations are out of bounds.
				if (annotation.start > msEnd)
					break;
				// Annotation is not within ms bounds. Try next.
				if (annotation.end < msStart)
					continue;

				// Annotation is within bounds, add to list..
				s_BulkSelection[actorID].push_back(annotation.id);
			}
		}

		void AnnotationOverlayLayer::HandleBulkSelection(ImGuiID id, ImRect bb)
		{

			ImGuiIO& io = ImGui::GetIO();

			if (ImGui::GetActiveID() != id)
			{
				// Check if bb contains mouse.
				if (!bb.Contains(io.MousePos)) return;
				// Check for interaction with current layer.
				if (ImGui::GetActiveID() != 0) return;
			}

			// Handle user-interaction for bulk selecting.
			bool held = io.MouseDown[0];
			bool clicked = io.MouseReleased[0];


			// Handle dragging behavior.
			if (held && io.KeyShift)
			{
				// Start selecting.
				if (!s_BulkSelecting)
				{
					ResetBulkSelection();
					s_BulkSelecting = true;
					s_SelectStart = io.MousePos;
				}

				// Set end of selection.
				s_SelectEnd = io.MousePos;
				ImGui::SetActiveID(id, ImGui::GetCurrentWindow());
			}

			// Handle clicking behavior.
			if (clicked && s_BulkSelecting)
			{
				// Call the calback function.
				params.onBulkSelect(FlattenSelection());

				// Reset state.
				ResetBulkSelection();
			}

		}


		std::vector<ObjectIdentifier> AnnotationOverlayLayer::FlattenSelection()
		{
			std::vector<ObjectIdentifier> ids;

			for (const auto& kv : s_BulkSelection)
			{
				uint32 actorID = kv.first;
				for (const uint32& id : kv.second)
				{
					ids.push_back({ id, actorID });
				}
			}

			return ids;
		}

	}; // End of namespace ImGuiEx.

}; // End of namespace app.