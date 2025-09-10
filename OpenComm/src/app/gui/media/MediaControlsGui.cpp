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

		void MediaControlsButtonsEx(MediaControlsParams& params, ImVec2 size_arg)
		{
			ImGuiStyle style = ImGui::GetStyle();

			// Create a region for the media control buttons.
			ImGui::PushStyleColor(ImGuiCol_FrameBg, style.Colors[ImGuiCol_WindowBg]);
			if (ImGui::BeginChildFrame(ImGui::GetID("media-control-buttons"), size_arg))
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

		void PtsLabelEx(string pts, const ImGuiID& id, const ImRect& bb)
		{
			ImGuiWindow* window = ImGui::GetCurrentWindow();
			ImGuiStyle& style = ImGui::GetStyle();
			ImDrawList* dl = window->DrawList;

			ImGui::ItemSize(bb);

			if (!ImGui::ItemAdd(bb, id))
			{
				return;
			}

			dl->PushClipRect(bb.Min, bb.Max);

			ImVec2 bbSize = bb.GetSize();
			// Adjust text size according to bb.
			const ImVec2 textSize = ImGui::CalcTextSize(pts.c_str());
			// Scale to fit inside the bounding box.
			//const ImVec2 scaledTextSize = ImClamp(textSize, bb.GetSize() - style.FramePadding * 2.0f, textSize);
			const ImVec2 scaledTextSize = bb.GetSize() - style.FramePadding * 2.0f;
			const ImVec2 textScale = scaledTextSize / textSize;
			const ImVec2 textPos = bb.Min + (ImVec2(glm::abs(bb.GetSize().y - textSize.y), glm::abs(bb.GetSize().y - textSize.y))) * 0.5f;

			const ImU32 textColor = ImGui::GetColorU32(ImGuiCol_Text);

			// Add text.
			dl->AddText
			(
				ImGui::GetCurrentContext()->Font,
				ImGui::GetCurrentContext()->FontSize * ImMin(textScale.x, textScale.y),
				textPos, textColor, pts.c_str()
			);
			dl->PopClipRect();

		}

		void ScrubberWidgetEx(MediaControlsParams& params, const ImRect& bb)
		{

			ImGuiWindow* window = ImGui::GetCurrentWindow();
			ImGuiStyle& style = ImGui::GetStyle();
			ImDrawList* dl = window->DrawList;

			// Layout & add item to the nav/input system
			ImGui::ItemSize(bb);

			ImGuiID id = ImGui::GetID("##media_scrubber");

			if (!ImGui::ItemAdd(bb, id))
			{
				return;
			}

			dl->PushClipRect(bb.Min, bb.Max);

			// ButtonBehavior drives hover/held/pressed and active ID
			bool hovered = false, held = false;
			const ImGuiButtonFlags flags = ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_PressedOnClickReleaseAnywhere;
			const bool released = ImGui::ButtonBehavior(bb, id, &hovered, &held, flags);

			// Value logic.
			uint64 min = params.maxPts > params.minPts ? params.minPts : params.maxPts;
			uint64 max = params.maxPts > params.minPts ? params.maxPts : params.minPts;
			uint64 pts = ImClamp(params.pts, min, max);
			uint64 range = max - min;

			float64 t = ImClamp(float64(pts - min) / float64(range), 0.0, 1.0);


			// User is currently interacting with the timeline.
			if (held || released)
			{
				float64 mx = ImClamp(ImGui::GetIO().MousePos.x, bb.Min.x, bb.Max.x);
				t = bb.GetWidth() > 0.0 ? (mx - bb.Min.x) / bb.GetWidth() : 0.0;
				pts = min + (uint64)((float64)range * t);

				// Handle correct user interaction.
				if (held)
				{
					params.OnScrubberDrag(pts);
				}
				else if (released)
				{
					params.OnScrubbingEnd(pts);
				}

				if (pts != params.pts)
				{
					//ImGui::MarkItemEdited(id);
					ImGui::SetActiveID(id, window);
				}
			}



			const float32 scrubberHeight = bb.GetHeight() * 0.5f;
			const ImVec2 scrubberStart(bb.Min.x, bb.Min.y + bb.GetHeight() * 0.5f - scrubberHeight * 0.5f);
			const ImVec2 scrubberEnd(bb.Max.x, scrubberStart.y + scrubberHeight);
			const ImVec2 scrubberProgress(bb.Min.x + bb.GetWidth() * t, scrubberEnd.y);

			ImU32 bgColor = ImGui::GetColorU32(ImGuiCol_TextDisabled);
			ImU32 progressColor = ImGui::GetColorU32(ImGuiCol_Text);

			dl->AddRectFilled(scrubberStart, scrubberEnd, bgColor, style.FrameRounding);
			if (t > 0.0)
			{
				dl->AddRectFilled(scrubberStart, scrubberProgress, progressColor, style.FrameRounding);
			}

			// Draw handle.
			if (hovered || held || released)
			{
				float32 circleRadius = scrubberHeight * 0.75f;
				ImVec2 circleCenter{ ImClamp(scrubberProgress.x, scrubberStart.x + circleRadius, scrubberEnd.x - circleRadius), scrubberProgress.y - scrubberHeight * 0.5f };
				window->DrawList->AddCircleFilled(circleCenter, circleRadius, ImGui::GetColorU32(ImGuiCol_ButtonHovered));
			}

			dl->PopClipRect();
		}

		void MediaScrubberEx(MediaControlsParams& params, ImVec2 size_arg)
		{
			ImGuiStyle& style = ImGui::GetStyle();

			// Create the region for the timeline scrubber.
			ImGui::PushStyleColor(ImGuiCol_FrameBg, ImGui::GetStyle().Colors[ImGuiCol_WindowBg]);

			
			ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_::ImGuiWindowFlags_NoScrollWithMouse;

			if (ImGui::BeginChildFrame(ImGui::GetID("media-control-scrubber"), size_arg, windowFlags))
			{
				ImGuiWindow* window = ImGui::GetCurrentWindow();


				// Get timestamps as strings.
				string pts = PTSFormatUtils::MillisecondsToString(params.pts);
				string ptsMax = PTSFormatUtils::MillisecondsToString(params.maxPts - params.minPts);


				// Resolve size / bounding box
				const ImVec2 avail = ImGui::GetContentRegionAvail();
				const ImVec2 pos = ImGui::GetCursorScreenPos();


				const ImVec2 widgetSize = ImGui::CalcItemSize(size_arg, avail.x, ImGui::GetFrameHeight());


				const float32 fontSize = avail.y - style.FramePadding.y * 2.0f;
				const float32 fontScale = fontSize / ImGui::GetCurrentContext()->FontSize;
				const ImVec2 ptsTextSize = ImGui::CalcTextSize(pts.c_str()) * fontScale;
				const ImVec2 ptsMaxTextSize = ImGui::CalcTextSize(ptsMax.c_str()) * fontScale;
				
				
				const ImVec2 scrubberSize(widgetSize.x - ptsTextSize.x - ptsMaxTextSize.x - style.ItemSpacing.x * 2.0f, widgetSize.y);

				const ImRect widgetBB(pos, pos + widgetSize);
				const ImRect ptsBB(pos, pos + ImVec2(ptsTextSize.x, widgetSize.y));

				const ImVec2 scrubberPos(pos.x + ptsBB.GetWidth() + style.ItemSpacing.x, pos.y);
				const ImRect scrubberBB(scrubberPos, scrubberPos + scrubberSize);

				const ImVec2 ptsMaxPos(pos.x + ptsBB.GetWidth() + scrubberBB.GetWidth() + style.ItemSpacing.x * 2.0f, pos.y);
				const ImRect ptsMaxBB(ptsMaxPos, ptsMaxPos + ImVec2(ptsMaxTextSize.x, widgetSize.y));


				/* Construct text for current pts. */

				ImGuiID ptsID = ImGui::GetID("##pts_id");
				PtsLabelEx(pts, ptsID, ptsBB);
				ImGui::SameLine();


				/* Construct the scrubber. */

				ScrubberWidgetEx(params, scrubberBB);
				ImGui::SameLine();


				/* Construct text for max pts. */

				ImGuiID ptsMaxID = ImGui::GetID("##pts_max_id");
				PtsLabelEx(ptsMax, ptsMaxID, ptsMaxBB);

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