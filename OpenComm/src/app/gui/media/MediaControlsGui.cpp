#include "MediaControlsGui.h"
#include <IconFontCppHeaders/IconsFontAwesome7.h>
#include <ImGui/imgui_internal.h>
#include "app/utilities/PTSFormatUtils.h"
#include "app/utilities/GuiCircleUtils.h"

#include "core/debug/Log.h"

namespace app
{

	namespace ImGuiEx
	{

		void MediaControlsButtonsEx(MediaControlsParams& params, ImVec2 size)
		{
			ImGuiStyle style = ImGui::GetStyle();

			// Create a region for the media control buttons.
			ImGui::PushStyleColor(ImGuiCol_FrameBg, style.Colors[ImGuiCol_WindowBg]);
			if (ImGui::BeginChildFrame(ImGui::GetID("media-control-buttons"), size))
			{

				// Calculate the button size. 
				ImVec2 avail = ImGui::GetContentRegionAvail();
				ImVec2 buttonSize{ avail.y, avail.y };

				// Calculate horizontal spacing.
				float32 horizontalSpacing = avail.x * 0.5f - (buttonSize.x * 3.0f + 2.0f * style.ItemSpacing.x) * 0.5f;
				ImGui::SetCursorPosX(horizontalSpacing);

				ImGui::BeginDisabled(params.controlsDisabled);
				// Skip to nearest frame back.
				if (ImGui::Button(ICON_FA_BACKWARD_STEP, buttonSize))
				{
					params.OnPreviousFrame();
				}
				ImGui::SameLine();
				// Toggle play/pause.
				if (ImGui::Button(params.paused ? ICON_FA_PLAY : ICON_FA_PAUSE, buttonSize))
				{
					params.OnPlayPause();
				}
				ImGui::SameLine();
				// Go to nearest frame forward.
				if (ImGui::Button(ICON_FA_FORWARD_STEP, buttonSize))
				{
					params.OnNextFrame();
				}
				ImGui::EndDisabled();

			} // End of drawing media control buttons.

			ImGui::PopStyleColor(); // Pop color pushed with ImGui::PushStyleColor(ImGuiCol_FrameBg, ImGui::GetStyle().Colors[ImGuiCol_WindowBg]);
			ImGui::EndChildFrame();
		}

		void MediaScrubberEx(MediaControlsParams& params, ImVec2 size)
		{
			ImGuiStyle& style = ImGui::GetStyle();

			// Create the region for the timeline scrubber.
			ImGui::PushStyleColor(ImGuiCol_FrameBg, ImGui::GetStyle().Colors[ImGuiCol_WindowBg]);
			if (ImGui::BeginChildFrame(ImGui::GetID("media-control-scrubber"), size))
			{
				// Get timestamps as strings.
				string pts = PTSFormatUtils::MillisecondsToString(params.pts);
				string ptsMax = PTSFormatUtils::MillisecondsToString(params.maxPts - params.minPts);

				//// Get timestamps as strings.
				//string pts = PTSFormatUtils::MillisecondsToString(params.pts);
				//string ptsMax = PTSFormatUtils::MillisecondsToString(params.maxPts - params.minPts);

				//// Calculate the leftover space.
				//ImVec2 pos = ImGui::GetCursorScreenPos();
				//ImVec2 avail = ImGui::GetContentRegionAvail();

				//ImGuiContext* g = ImGui::GetCurrentContext();
				//ImGuiWindow* window = g->CurrentWindow;

				//// Add text for pts.
				//ImVec2 textSizePts = ImGui::CalcTextSize(pts.c_str());
				//float32 fontSizePts = 0.8f * avail.y;
				//float32 fontScalePts = fontSizePts / g->FontSize;
				//textSizePts = ImVec2{ textSizePts.x * fontScalePts, textSizePts.y * fontScalePts };

				//ImVec2 textPosPts = { pos.x + style.ItemSpacing.x + style.FramePadding.x, pos.y + 0.1f * avail.y };
				//window->DrawList->AddText(g->Font, fontSizePts, textPosPts, ImGui::ColorConvertFloat4ToU32(style.Colors[ImGuiCol_Text]), pts.c_str());

				//// Add text for max.
				//ImVec2 textSizeMax = ImGui::CalcTextSize(ptsMax.c_str());
				//float32 fontSizeMax = 0.8f * avail.y;
				//float32 fontScaleMax = fontSizeMax / g->FontSize;
				//textSizeMax = ImVec2{ textSizeMax.x * fontScaleMax, textSizeMax.y * fontScaleMax };

				//ImVec2 textPosMax = { pos.x + avail.x - style.ItemSpacing.x - textSizePts.x - style.FramePadding.x, pos.y + 0.1f * avail.y };
				//window->DrawList->AddText(g->Font, fontSizeMax, textPosMax, ImGui::ColorConvertFloat4ToU32(style.Colors[ImGuiCol_Text]), ptsMax.c_str());

				//// Draw the scrubber.
				//float32 scrubberWidth = (textPosMax.x - style.ItemSpacing.x - style.FramePadding.x) - (textPosPts.x + textSizePts.x + style.ItemSpacing.x - style.FramePadding.x);
				//float32 scrubberHeight = avail.y * 0.5f;

				//ImVec2 scrubberMin{ textPosPts.x + textSizePts.x + style.ItemSpacing.x, pos.y + 0.25f * avail.y };
				//ImVec2 scrubberMax{ scrubberMin.x + scrubberWidth, scrubberMin.y + scrubberHeight };

				//window->DrawList->AddRectFilled(scrubberMin, scrubberMax, ImGui::ColorConvertFloat4ToU32(style.Colors[ImGuiCol_::ImGuiCol_TextDisabled]), style.FrameRounding);

				//// Add progress bar if we have any media in the tool.
				//ImVec2 scrubberProgressMax{ scrubberMin.x + scrubberWidth * (float32)glm::min(1.0, ((float64)params.pts / float64(params.maxPts - params.minPts))), scrubberMin.y + scrubberHeight };
				//if (params.pts > params.minPts)
				//{
				//	window->DrawList->AddRectFilled(scrubberMin, scrubberProgressMax, 0xFFFFFFFF, style.FrameRounding);
				//}

				//if (!params.controlsDisabled)
				//{
				//	// Check if user hovers mouse inside of the progress bar. 
				//	ImRect scrubberRect{ scrubberMin, scrubberMax };

				//	ImVec2 cursorPos{ float32(input.CursorPosition().x), float32(input.CursorPosition().y) };

				//	if (scrubberRect.Contains(cursorPos) && !ImGui::IsAnyItemActive())
				//	{
				//		// Highlight the timeline scrubber.
				//		window->DrawList->AddRect(scrubberMin, scrubberMax, 0xFFFFFFFF, style.FrameRounding);

				//		float32 circleRadius = scrubberHeight * 0.75f;// *0.55f;
				//		ImVec2 circleCenter{ scrubberProgressMax.x, scrubberProgressMax.y - scrubberHeight * 0.5f };
				//		window->DrawList->AddCircleFilled(circleCenter, circleRadius, ImGui::ColorConvertFloat4ToU32(style.Colors[ImGuiCol_::ImGuiCol_ButtonHovered]));


				//		// If user clicks within the timeline, we start scrubbing.
				//		if (!params._isScrubbing && input.MouseButtonDown(core::MouseButton::Left))
				//		{
				//			uint64 pts = params.pts;

				//			// Check if pressed outside of the circle.
				//			ImCircle circle{ circleCenter, circleRadius };
				//			if (!circle.Contains(cursorPos))
				//			{
				//				// Calculate where the user pressed inside of the scrubber bar.
				//				float64 progress = glm::clamp((cursorPos.x - scrubberMin.x) / scrubberWidth, 0.0f, 1.0f);
				//				pts = uint64(progress * float64(params.maxPts - params.minPts));
				//			}

				//			if (params.OnScrubbingStart(pts))
				//			{
				//				params._isScrubbing = true;
				//			}
				//		}
				//	} // End of if scrubberRect.Contains(cursorPos).

				//	// Check if sser is currently scrubbing the timeline.
				//	if (params._isScrubbing)
				//	{
				//		// Calculate where the user pressed inside of the scrubber bar.
				//		float64 progress = glm::clamp((cursorPos.x - scrubberMin.x) / scrubberWidth, 0.0f, 1.0f);
				//		uint64	pts = uint64(progress * float64(params.maxPts - params.minPts));


				//		if (input.MouseButtonUp(core::MouseButton::Left))
				//		{
				//			params.OnScrubbingEnd(pts);
				//			params._isScrubbing = false;
				//		}
				//		else
				//		{
				//			params.OnScrubberDrag(pts);
				//		}
				//	}
				//}

			} // End of drawing media scrubber bar.

			ImGui::PopStyleColor(); // Pop color pushed with ImGui::PushStyleColor(ImGuiCol_FrameBg, ImGui::GetStyle().Colors[ImGuiCol_WindowBg]);
			ImGui::EndChildFrame();
		}

		void MediaControlsGui(core::InputHandler& input, float32 contentScaleY, MediaControlsParams& params)
		{
			ImGuiWindowFlags windowFlags =
				ImGuiWindowFlags_NoCollapse;

			if (ImGui::Begin("Media controls", nullptr, windowFlags))
			{

				// Calculate the width of the scrubber.
				float32 contentWidth = ImGui::GetContentRegionAvail().x;
				float32 contentHeight = 50 * contentScaleY;

				ImVec2 buttonRegionSize(contentWidth, contentHeight * 0.67f);
				ImVec2 scrubberRegionSize(contentWidth, contentHeight * 0.33f);

				MediaControlsButtonsEx(params, buttonRegionSize);
				MediaScrubberEx(params, scrubberRegionSize);
				

			}; // End of ImGui::Begin().

			ImGui::End();
		}

	}; // End of namespace ImGuiEx.

}; // End of namespace app.