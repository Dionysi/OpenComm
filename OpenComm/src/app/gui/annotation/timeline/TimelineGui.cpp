#include "TimelineGui.h"
#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>

#include <IconFontCppHeaders/IconsFontAwesome7.h>

#include "app/gui/widgets/VolumeSlider.h"
#include "app/gui/widgets/ResizableScrollBar.h"
#include "app/utilities/PTSFormatUtils.h"

#include "OpenComm.h"

namespace app
{

	namespace ImGuiEx
	{
		struct AnnotationTimelineGuiInternal
		{
			// Media/button control region.
			const float32 controlRegionWidth = 120;
			const float32 actorRegionHeight = 50;

		} timelineGuiInternal;


		bool BeginAnnotationTimelineGui(TimelineGuiCtx& ctx)
		{

			if (!ImGui::Begin("Annotation timeline", nullptr))
			{
				ImGui::End();
				return false;
			}

			// Fix gui context just in case.
			TimelineGuiCtxInternal& ctxi = TimelineGuiLayer::GetInternalCtx(ctx);

			ctx.pts = ImClamp(ctx.pts, ctx.minPts, ctx.maxPts);

			if (ctxi.scrollBarMaxWidth > 0)
			{
				ctxi.scrollBarWidth = ImMin(ctxi.scrollBarWidth, ctxi.scrollBarMaxWidth);
			}


			return true;
		}

		void EndAnnotationTimelineGui(TimelineGuiCtx& ctx)
		{
			core::Window& window = OpenComm::Window();
			ImGuiStyle& style = ImGui::GetStyle();

			// Content size.
			ImVec2 pos = ImGui::GetCursorScreenPos();
			ImVec2 size = ImGui::GetContentRegionAvail();

			ImVec2 frameSize(0.0f, 15.0f * window.m_ContentScaleY);

			ImGui::PushStyleColor(ImGuiCol_FrameBg, style.Colors[ImGuiCol_::ImGuiCol_FrameBg]);
			ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

			ImGuiID id = ImGui::GetID("##scrollbar_region");
			if (ImGui::BeginChildFrame(id, frameSize, windowFlags))
			{
				TimelineGuiCtxInternal& ctxi = TimelineGuiLayer::GetInternalCtx(ctx);

				ResizableScrollBarParams params
				{
					ctxi.scrollBarWidth,
					ctxi.scrollBarOffset,
					[&](float32 offset)
					{
						ctxi.scrollBarOffset = offset;
					},
					[&](float32 width, float32 offset)
					{
						ctxi.scrollBarWidth = width;
						ctxi.scrollBarOffset = offset;
					}
				};

				ResizableScrollBar(params, ctxi.scrollBarMaxWidth);
			}
			ImGui::EndChildFrame();



			ImGui::PopStyleColor(); // Pop color pushed with ImGui::PushStyleColor(ImGuiCol_FrameBg, style.Colors[ImGuiCol_WindowBg]);

			ImGui::End();
		}


		bool ConstructControlsGuiEx(ImVec2 frameSize, TimelineGuiCtx& ctx, ActorGuiParams& actorParams, float32 msPerPixel)
		{
			// Generate ID for actor.
			ImGuiID id = ImGui::GetID((string("##actor_control_") + std::to_string(actorParams.actorID)).c_str());
			// Configure window flags.
			ImGuiWindowFlags windowFlags = ImGuiWindowFlags_::ImGuiWindowFlags_NoTitleBar;

			if (!ImGui::BeginChildFrame(id, frameSize, windowFlags))
			{
				ImGui::EndChildFrame();
				return false;
			}

			ImVec2 pos = ImGui::GetCursorScreenPos();
			ImVec2 size = ImGui::GetContentRegionAvail();
			ImRect bb(pos, pos + size);

			/* Display actor label. */

			// Position the text.
			float32 labelTextWidth = ImGui::CalcTextSize(actorParams.label.c_str()).x;
			float32 xOffset = (frameSize.x - labelTextWidth);
			ImGui::SetCursorPosX(ImGui::GetCursorPosX() + xOffset - ImGui::GetStyle().ItemSpacing.x);


			ImVec2 textPos = ImGui::GetCursorScreenPos();
			ImVec2 textSize = ImGui::CalcTextSize(actorParams.label.c_str());
			ImRect tbb(textPos, textPos + textSize);

			ImGuiID tid = ImGui::GetID((string("##actor_label_") + std::to_string(actorParams.actorID)).c_str());

			// Handle user intraction with label.
			ImGuiStyle& style = ImGui::GetStyle();
			ImDrawList* drawlist = ImGui::GetCurrentWindow()->DrawList;
			ImU32 tcol = ImGui::GetColorU32(ImGuiCol_Text);

			ImGui::ItemSize(tbb);

			// Handle user input.
			ImGuiButtonFlags flags = ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_PressedOnClickRelease;
			bool held, hovered;
			bool clicked = ImGui::ButtonBehavior(tbb, tid, &hovered, &held, flags);

			if (held || hovered)
			{
				drawlist->AddRect(tbb.Min, tbb.Max, tcol, style.FrameRounding);

				if (hovered)
				{
					ImGui::SetTooltip("Press to adjust");
				}
			}
			drawlist->AddText(tbb.Min, tcol, actorParams.label.c_str());

			if (held || clicked)
			{
				ImGui::SetActiveID(tid, ImGui::GetCurrentWindow());
			}

			// Call callback for changing the label.
			if (clicked)
			{
				actorParams.onLabelChangePressed(actorParams.actorID);
			}


			/* Construct GetVolume slider. */

			// Construct slider for GetVolume controls.
			float32 volume = actorParams.hasAudio ? actorParams.volume : 0.0f;
			bool finishedVolumeChange = false;
			ImGui::BeginDisabled(!actorParams.hasAudio);
			if (VolumeSlider(volume, actorParams.minVolume, actorParams.maxVolume, 1.0f, finishedVolumeChange, ImVec2(0.0f, 0.0f), actorParams.muted))
			{
				// Safeguard even though we use ImGui::BeginDisabled().
				if (actorParams.hasAudio)
				{
					actorParams.onVolumeChange(actorParams.actorID, volume);

					if (finishedVolumeChange)
					{
						actorParams.onVolumeChangeEnd(actorParams.actorID, volume);
					}
				}
			}
			ImGui::EndDisabled();


			/* Construct the media and gui control buttons. */

			ImGui::BeginDisabled(!actorParams.hasAudio);		// Disable buttons if no audio.
			// Toggle mute. Hold Ctrl for mute others.
			if (ImGui::Button(
				actorParams.muted ? ICON_FA_VOLUME_XMARK :
				actorParams.volume == 0.0f ? ICON_FA_VOLUME_OFF :
				actorParams.volume >= 1.0f ? ICON_FA_VOLUME_HIGH :
				ICON_FA_VOLUME_LOW))
			{
				// Check if the user is holding down the shift button.
				if (ImGui::IsKeyDown(ImGuiKey_LeftShift))
				{
					actorParams.onToggleMuteOthers(actorParams.actorID);
				}
				else
				{
					actorParams.onToggleMute(actorParams.actorID);
				}
			}

			if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
			{
				ImGui::SetTooltip("Mute stream. Shift-click to mute others.");
			}
			ImGui::EndDisabled();

			// Video control buttons.
			// Only render if the actor has a video.
			if (actorParams.hasVideo)
			{
				// Toggle display video.
				ImGui::SameLine();
				if (ImGui::Button(
					!actorParams.showVideoPlayer ? ICON_FA_VIDEO_SLASH :
					ICON_FA_VIDEO
				))
				{
					actorParams.onToggleVideoPlayer(actorParams.actorID);
				}

				if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
				{
					ImGui::SetTooltip("Toggle video player.");
				}

				// Toggle display thumbnails.
				ImGui::SameLine();
				if (ImGui::Button(
					actorParams.showThumbnails ? ICON_FA_WAVE_SQUARE :
					ICON_FA_PHOTO_FILM
				))
				{
					actorParams.onToggleThumbnails(actorParams.actorID);
				}


				if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
				{
					actorParams.showThumbnails ?
						ImGui::SetTooltip("Display audio wave.") :
						ImGui::SetTooltip("Display video thumbnails.");
				}
			}

			// Construct button for adjusting the playback offset. 
			if (actorParams.displayPlaybackOffsetButton)
			{
				ImGui::SameLine();

				ImGuiIO& io = ImGui::GetIO();
				float32 dx = io.MouseDelta.x * msPerPixel;

				ImGuiButtonFlags flags = ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_PressedOnClickReleaseAnywhere;
				if (ImGui::ButtonEx(ICON_FA_ARROWS_LEFT_RIGHT_TO_LINE, ImVec2(0, 0), flags))
				{
					int64 offset = actorParams.onPlaybackOffsetChangeEnd(actorParams.actorID, dx);
					ImGui::SetMouseCursor(ImGuiMouseCursor_Arrow);

				}
				if (ImGui::IsItemActive())
				{
					ImGui::SetMouseCursor(ImGuiMouseCursor_None);
					int64 offset = actorParams.onPlaybackOffsetChange(actorParams.actorID, dx);

					ImVec2 buttonCenter = ImGui::GetItemRectMin() + ImGui::GetItemRectSize() * 0.5f;

					// Check if outside of window, reset mouse position.
					// This is a "janky" method of fixing the mouse within
					// the "same" position for an endless scroll. 
					if (!bb.Contains(io.MousePos))
					{
						ImGui::TeleportMousePos(buttonCenter);
					}

					// Draw a label to display the playback offset.
					string offsetText = PTSFormatUtils::MillisecondsToString(offset);
					ImVec2 textSize = ImGui::CalcTextSize(offsetText.c_str());
					ImVec2 textPos = buttonCenter - textSize * 0.5f;

					drawlist->AddRectFilled(textPos - style.FramePadding, textPos + textSize + style.FramePadding * 2.0f, ImGui::GetColorU32(ImGuiCol_FrameBgActive), style.FrameRounding);
					drawlist->AddText(textPos, ImGui::GetColorU32(ImGuiCol_Text), offsetText.c_str());
				}

				if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
				{
					ImGui::SetTooltip("Adjust media playback offset.");
				}

			}

			ImGui::EndChildFrame();
			return true;
		}

		bool ConstructLayersGuiEx(ImVec2 frameSize, TimelineGuiCtx& ctx, ActorGuiData& guiData)
		{
			// Generate ID for actor.
			ImGuiID id = ImGui::GetID((string("##actor_layers_") + std::to_string(guiData.actorParams.actorID)).c_str());
			// Configure window flags.
			ImGuiWindowFlags windowFlags = ImGuiWindowFlags_::ImGuiWindowFlags_NoTitleBar;

			if (!ImGui::BeginChildFrame(id, frameSize, windowFlags))
			{
				ImGui::EndChildFrame();
				return false;
			}

			// If no layers, do nothing.
			if (guiData.layers.size() == 0)
			{
				ImGui::EndChildFrame();
				return true;
			}

			// Push a clipping rectangle to ensure drawing within child frame region.
			ImVec2 min = ImGui::GetCursorScreenPos();
			ImVec2 max = min + ImGui::GetContentRegionAvail();
			ImRect bb{ min, max };

			// Push the clipping rect once, since each layer has the same content region for drawing the GUI.
			ImGui::PushClipRect(min, max, true);

			// Register the bounding box in ImGui.
			ImGui::ItemSize(bb);


			// Split the drawlist in the number of layers available.
			ImDrawList* drawlist = ImGui::GetWindowDrawList();

			ImDrawListSplitter splitter;
			splitter.Split(drawlist, guiData.layers.size());


			// Draw the GUI layers for the actor. The layers are drawn in reverse
			// order to ensure proper input handling. However, the drawlist are passed
			// in reversed order as well to ensure right overlapped rendering.
			int32 i = guiData.layers.size() - 1;
			string layerID("##layer_index_");


			for (auto it = guiData.layers.rbegin(); it < guiData.layers.rend(); it++)
			{
				TimelineGuiLayer* layer = guiData.layers[i].get();
				// Push unique id for the layer.
				ImGui::PushID((layerID + std::to_string(i)).c_str());

				// Set the current channel for the drawlist.
				splitter.SetCurrentChannel(drawlist, i--);

				//layer->DrawGui(drawlist, ctx, bb, i, guiData.actorParams.actorID, guiData.actorParams.offset);
				it->get()->DrawGui(drawlist, ctx, bb, i, guiData.actorParams.actorID, guiData.actorParams.playbackOffset);

				ImGui::PopID();
			}

			// Merge the channels in the drawlist.
			splitter.Merge(drawlist);

			// Pop the clipping rectangle for the child frame region.
			ImGui::PopClipRect();

			ImGui::EndChildFrame();
			return true;
		}


		bool ConstructActorTimelineGui(TimelineGuiCtx& ctx, ActorGuiData& guiData)
		{

			ImGuiStyle& style = ImGui::GetStyle();
			// Content size.
			ImVec2 pos = ImGui::GetCursorScreenPos();
			ImVec2 size = ImGui::GetContentRegionAvail();


			core::Window& window = OpenComm::Window();
			ImVec2 controlRegionSize{ window.m_ContentScaleX * timelineGuiInternal.controlRegionWidth, window.m_ContentScaleY * timelineGuiInternal.actorRegionHeight };
			ImVec2 layerRegionSize{ 0.0f, window.m_ContentScaleY * timelineGuiInternal.actorRegionHeight };


			// Construct the control region.
			TimelineGuiCtxInternal& ctxi = TimelineGuiLayer::GetInternalCtx(ctx);
			float32 msPerPixel = TimelineGuiLayer::GetVisibleMilliseconds(ctx) / (size.x - controlRegionSize.x - style.ItemSpacing.x);

			if (!ConstructControlsGuiEx(controlRegionSize, ctx, guiData.actorParams, msPerPixel))
			{
				return false;
			}

			// Place layer-gui's next to the control region.
			ImGui::SameLine();

			if (!ConstructLayersGuiEx(layerRegionSize, ctx, guiData))
			{
				return false;
			}

			return true;
		}

		float32 GetActorTimelineGuiHeight()
		{
			return timelineGuiInternal.actorRegionHeight * OpenComm::Window().m_ContentScaleY;
		}

	}; // End of namespace ImGuiEx.

}; // End of namespace app.