#include "AnnotationGui.h"
#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>
#include <IconFontCppHeaders/IconsFontAwesome7.h>

#include "app/gui/widgets/Slider.h"

#include "OpenComm.h"

namespace app
{

	namespace ImGuiEx
	{
		static uint32 s_ImGuiIDCounter = 0;

		bool BeginAnnotationGui(AnnotationGuiCtx& ctx)
		{
			// Reset the id counter.
			s_ImGuiIDCounter = 0;

			if (!ImGui::Begin("Annotation timeline", nullptr))
			{
				ImGui::End();
				return false;
			}

			return true;
		}

		void EndAnnotationGui(AnnotationGuiCtx& ctx)
		{

			ImGui::End();
		}


		bool ConstructControlRegionGuiEx(ImVec2 frameSize, AnnotationGuiCtx& ctx, ActorGuiParams& actorParams)
		{
			// Generate ID for actor.
			ImGuiID id = ImGui::GetID((string("##actor_control_") + std::to_string(s_ImGuiIDCounter++)).c_str());
			// Configure window flags.
			ImGuiWindowFlags windowFlags = ImGuiWindowFlags_::ImGuiWindowFlags_NoTitleBar;

			if (!ImGui::BeginChildFrame(id, frameSize, windowFlags))
			{
				ImGui::EndChildFrame();
				return false;
			}

			/* Display actor label. */

			// Position the text.
			float32 labelTextWidth = ImGui::CalcTextSize(actorParams.label.c_str()).x;
			float32 xOffset = (frameSize.x - labelTextWidth);
			ImGui::SetCursorPosX(ImGui::GetCursorPosX() + xOffset - ImGui::GetStyle().ItemSpacing.x);

			//ImGui::Text(actorParams.label.c_str());
			string tmp;
			tmp.resize(32);
			std::copy(actorParams.label.begin(), actorParams.label.end(), tmp.begin());
			if (ImGui::InputText("##actor_label_input", tmp.data(), tmp.size()))
			{
				// TODO: on label change.
			}

			/* Construct volume slider. */

			// Construct slider for volume controls.
			float32 volume = actorParams.volume;
			if (Slider(volume, actorParams.minVolume, actorParams.maxVolume, 1.0f))
			{
				actorParams.onVolumeChange(actorParams.actorID, volume);
			}	



			/* Construct the media and gui control buttons. */

			// Toggle mute. Hold Ctrl for mute others.
			if (ImGui::Button(
				actorParams.muted ? ICON_FA_VOLUME_XMARK :
				actorParams.volume == 0.0f ? ICON_FA_VOLUME_OFF :
				actorParams.volume >= 1.0f ? ICON_FA_VOLUME_HIGH :
				ICON_FA_VOLUME_LOW))
			{
				// Check if the user is holding down the shift button.
				if (ImGui::IsKeyDown(ImGuiKey_LeftCtrl))
				{
					actorParams.onToggleMuteOthers(actorParams.actorID);
				}
				else
				{
					actorParams.onToggleMute(actorParams.actorID);
				}
			}

			// Video control buttons. Do not render if no video.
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

				// Toggle display thumbnails.
				ImGui::SameLine();
				if (ImGui::Button(
					!actorParams.showThumbnails ? ICON_FA_WAVE_SQUARE :
					ICON_FA_PHOTO_FILM
				))
				{
					actorParams.onToggleThumbnails(actorParams.actorID);
				}
			}

			ImGui::EndChildFrame();
			return true;
		}

		bool ConstructAnnotationLayerGuiEx(ImVec2 frameSize, AnnotationGuiCtx& ctx, ActorGuiData& guiData)
		{
			// Generate ID for actor.
			ImGuiID id = ImGui::GetID((string("##actor_control_") + std::to_string(s_ImGuiIDCounter++)).c_str());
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
			ImVec2 contentsize = ImGui::GetContentRegionAvail();
			ImVec2 max{ min.x + contentsize.x, min.y + contentsize.y };
			ImGui::PushClipRect(min, max, true);


			// Split the drawlist in the number of layers available.
			ImDrawList* drawlist = ImGui::GetWindowDrawList();

			ImDrawListSplitter splitter;
			splitter.Split(drawlist, guiData.layers.size());


			// Draw the GUI for each of the layers.
			int32 i = 0;
			for (std::unique_ptr<AnnotationGuiLayer>& layer : guiData.layers)
			{
				// Set the current channel for the drawlist.
				splitter.SetCurrentChannel(drawlist, i++);

				layer->DrawGui(drawlist, ctx);
			}

			// Handle user interactions from top to bottom.
			for (auto it = guiData.layers.rbegin(); it != guiData.layers.rend(); it++)
			{
				if (it->get()->OnInteraction(ctx))
				{
					// Interaction consumed.
					break;
				}
			}

			// Merge the channels in the drawlist.
			splitter.Merge(drawlist);

			// Pop the clipping rectangle for the child frame region.
			ImGui::PopClipRect();

			ImGui::EndChildFrame();
			return true;
		}


		bool ConstructActorGui(AnnotationGuiCtx& ctx, ActorGuiData& guiData)
		{

			ImGuiStyle& style = ImGui::GetStyle();
			// Content size.
			ImVec2 pos = ImGui::GetCursorScreenPos();
			ImVec2 size = ImGui::GetContentRegionAvail();

			core::Window& window = OpenComm::GetWindow();

			// Media/button control region.
			constexpr float32 c_controlWidth = 120;
			constexpr float32 c_actorHeight = 60;

			ImVec2 controlRegionSize{ window.m_ContentScaleX * c_controlWidth, window.m_ContentScaleY * c_actorHeight };
			ImVec2 layerRegionSize{ 0.0f, window.m_ContentScaleY * c_actorHeight };

			ImGui::PushStyleColor(ImGuiCol_FrameBg, style.Colors[ImGuiCol_::ImGuiCol_FrameBg]);

			// Construct the control region.
			if (!ConstructControlRegionGuiEx(controlRegionSize, ctx, guiData.controlParams))
			{
				ImGui::PopStyleColor(); // Pop color pushed with ImGui::PushStyleColor(ImGuiCol_FrameBg, style.Colors[ImGuiCol_WindowBg]);
				return false;
			}

			// Place layer-gui's next to the control region.
			ImGui::SameLine();

			if (!ConstructAnnotationLayerGuiEx(layerRegionSize, ctx, guiData))
			{
				ImGui::PopStyleColor(); // Pop color pushed with ImGui::PushStyleColor(ImGuiCol_FrameBg, style.Colors[ImGuiCol_WindowBg]);
				return false;
			}


			ImGui::PopStyleColor(); // Pop color pushed with ImGui::PushStyleColor(ImGuiCol_FrameBg, style.Colors[ImGuiCol_WindowBg]);
			return true;
		}

	}; // End of namespace ImGuiEx.

}; // End of namespace app.