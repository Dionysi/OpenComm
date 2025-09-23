#include "VolumeSlider.h"
#include "OpenComm.h"

#include <ImGui/imgui_internal.h>
#include <core/debug/Log.h>

namespace app
{

	namespace ImGuiEx
	{
		struct
		{
			/*
			* Active VolumeSlider widget id.
			*/
			ImGuiID activeID = 0;
			/*
			* Active VolumeSlider widget volume.
			*/
			float32 volume = 0.0f;

		} volumeSliderInternal;

		bool SliderEx(float32& v, float32 min, float32 max, bool& finishedInteraction, const ImRect& bb, bool muted)
		{
			ImGuiWindow* window = ImGui::GetCurrentWindow();

			// Layout & add item to the nav/input system
			ImGui::ItemSize(bb);

			ImGuiID id = ImGui::GetID("##imguiex_slider");

			if (!ImGui::ItemAdd(bb, id))
			{
				return false;
			}

			// ButtonBehavior drives hover/held/pressed and active ID
			bool hovered = false, held = false;
			const ImGuiButtonFlags flags = ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_PressedOnClickReleaseAnywhere;
			const bool pressed = ImGui::ButtonBehavior(bb, id, &hovered, &held, flags);

			// Value logic
			const float32 lo = (min < max) ? min : max;
			const float32 hi = (min < max) ? max : min;
			const float32 range = (hi > lo) ? (hi - lo) : 0.0f;

			float32 old = v;
			float32  t = ImClamp((range > 0.0f) ? (v - lo) / range : 0.0f, 0.0f, 1.0f);

			if (held && range > 0.0f)
			{
				float32 mx = ImGui::GetIO().MousePos.x;
				float32 x = (mx < bb.Min.x) ? bb.Min.x : (mx > bb.Max.x ? bb.Max.x : mx);
				t = (bb.GetWidth() > 0.0f) ? (x - bb.Min.x) / bb.GetWidth() : 0.0f;

				volumeSliderInternal.volume = v = lo + t * range;

				// Set the active id.
				ImGui::SetActiveID(id, ImGui::GetCurrentWindow());

				if (volumeSliderInternal.activeID != id)
				{
					volumeSliderInternal.activeID = id;
					volumeSliderInternal.volume = v;
				}

				// Mark edited for end-user "AfterEdit" detection
				if (v != old)
				{
					ImGui::MarkItemEdited(id);
				}

			}
			// Reset active id.
			else if (volumeSliderInternal.activeID == id)
			{
				volumeSliderInternal.activeID = 0;
			}


			// Whenever the user releases pressing on the slider, we set the finish interaction value.
			if (pressed)
			{
				finishedInteraction = true;
				v = volumeSliderInternal.volume;
			}

			// Rendering
			ImDrawList* dl = window->DrawList;
			const ImGuiStyle& s = ImGui::GetStyle();
			dl->PushClipRect(bb.Min, bb.Max, true);

			const ImU32 colorBg = ImGui::GetColorU32(muted ? ImGuiCol_TextDisabled : ImGuiCol_Text);
			const ImU32 colorGrab = ImGui::GetColorU32(muted ? ImGuiCol_TextDisabled : ImGuiCol_Text);

			const ImVec2 lineStart(bb.Min.x, bb.Min.y + bb.GetHeight() * 0.5f);
			const ImVec2 lineEnd(bb.Max.x, lineStart.y);
			dl->AddLine(lineStart, lineEnd, colorBg, 1.0f * OpenComm::GetWindow().m_ContentScaleY);

			// Calculate handle center.
			const float32 handleRadius = bb.GetHeight() * 0.4f;
			const float32 centerX = ImClamp(lineStart.x + bb.GetWidth() * t, lineStart.x + handleRadius, lineEnd.x - handleRadius);
			const ImVec2 handleCenter(centerX, lineStart.y);
			dl->AddCircleFilled(handleCenter, handleRadius, colorGrab);

			// Nav highlight
			ImGui::RenderNavHighlight(bb, id);

			dl->PopClipRect();

			return (v != old) || finishedInteraction;
		}

		bool SliderLabelEx(float32& v, float32 defaultValue, bool& finishedInteraction, const ImRect& bb, bool muted)
		{
			ImGuiWindow* window = ImGui::GetCurrentWindow();

			// Layout & add item to the nav/input system
			ImGui::ItemSize(bb);

			ImGuiID id = ImGui::GetID("##imguiex_slider_label");

			if (!ImGui::ItemAdd(bb, id))
			{
				return false;
			}

			// Store the old value. 
			float32 old = v;

			// ButtonBehavior drives hover/held/pressed and active ID
			bool hovered = false, held = false;
			const ImGuiButtonFlags flags = ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_PressedOnClickReleaseAnywhere;
			bool clicked = ImGui::ButtonBehavior(bb, id, &hovered, &held, flags);
			// Reset to default value when the user presses the label.
			if (clicked)
			{
				v = defaultValue;
			}

			// Mark edited for end-user "AfterEdit" detection
			if (v != old)
			{
				ImGui::SetActiveID(id, ImGui::GetCurrentWindow());
				ImGui::MarkItemEdited(id);
			}


			// Rendering
			ImGuiStyle& style = ImGui::GetStyle();
			ImDrawList* dl = window->DrawList;
			dl->PushClipRect(bb.Min, bb.Max, true);

			// Draw label.
			char text[16];
			ImFormatString(text, sizeof(text), "%.2f", v);

			// Adjust text size according to bb.
			const ImVec2 textSize = ImGui::CalcTextSize(text);
			// Scale to fit inside the button.
			const ImVec2 scaledTextSize = bb.GetSize() - style.FramePadding * 2.0f;
			const ImVec2 textScale = scaledTextSize / textSize;
			const ImVec2 textPos = bb.Min + (ImVec2(bb.GetWidth(), bb.GetHeight()) - textSize) * 0.5f + style.FramePadding;

			const ImU32 textColor = ImGui::GetColorU32(muted ? ImGuiCol_TextDisabled : ImGuiCol_Text);
			const ImU32 buttonColor = hovered || held ? ImGui::GetColorU32(ImGuiCol_ButtonHovered) :
				clicked ? ImGui::GetColorU32(ImGuiCol_ButtonActive) :
				ImGui::GetColorU32(ImGuiCol_Button);

			dl->AddRectFilled(bb.Min, bb.Max, buttonColor, style.FrameRounding);
			dl->AddText
			(
				ImGui::GetCurrentContext()->Font,
				ImGui::GetCurrentContext()->FontSize * ImMin(textScale.x, textScale.y),
				textPos, textColor, text
			);

			// Nav highlight
			ImGui::RenderNavHighlight(bb, id);
			dl->PopClipRect();

			bool pressed = (v != old);

			// Whenever the user interacts, it also indicates that they immediately finish their interaction.
			if (pressed) 
				finishedInteraction = true;

			return pressed; 
		}

		bool VolumeSlider(float32& v, float32 min, float32 max, float32 defaultValue, bool& finishedInteraction, ImVec2 size_arg, bool muted)
		{
			ImGuiWindow* window = ImGui::GetCurrentWindow();
			if (window->SkipItems)
				return false;

			ImGuiStyle& style = ImGui::GetStyle();

			// Resolve size / bounding box
			const ImVec2 avail = ImGui::GetContentRegionAvail();
			const ImVec2 pos = ImGui::GetCursorScreenPos();

			char buffer[16];
			ImFormatString(buffer, sizeof(buffer), "%.2f", v);
			const ImVec2 labelSize = ImGui::CalcTextSize(buffer);
			const ImVec2 widgetSize = ImGui::CalcItemSize(size_arg, avail.x, ImGui::GetFrameHeight());
			const ImVec2 sliderSize(widgetSize.x - labelSize.x - style.ItemSpacing.x, widgetSize.y);

			const ImRect widgetBB(pos, pos + widgetSize);
			const ImRect sliderBB(pos, pos + sliderSize);
			const ImVec2 labelMin(pos.x + sliderSize.x + style.ItemSpacing.x, pos.y);
			const ImRect labelBB(labelMin, ImVec2(labelMin.x + labelSize.x, labelMin.y + widgetSize.y));


			// Use the address of 'v' as a stable ID (no label in signature)
			ImGui::PushID(&v);

			// Construct widget.
			bool c0 = SliderEx(v, min, max, finishedInteraction, sliderBB, muted);
			ImGui::SameLine();
			bool c1 = SliderLabelEx(v, defaultValue, finishedInteraction, labelBB, muted);


			ImGui::PopID();

			return c0 || c1;
		}

	}; // End of namespace ImGuiEx.

}; // End of namespace app.