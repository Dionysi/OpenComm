#include "GuiStyle.h"


#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>

namespace app
{

	/* Light profile. */
	static constexpr int hue_light = 140;

	static constexpr int sat_main_light = 180;
	static constexpr int val_main_light = 161;

	static constexpr int sat_area_light = 124;
	static constexpr int val_area_light = 100;

	static constexpr int sat_back_light = 59;
	static constexpr int val_back_light = 40;


	/* Dark profile. */

	static constexpr int hue_dark = 140;

	static constexpr int sat_main_dark = 200;
	static constexpr int val_main_dark = 220;

	static constexpr int sat_area_dark = 255;
	static constexpr int val_area_dark = 65;

	static constexpr int sat_back_dark = 59;
	static constexpr int val_back_dark = 20;


	/* Hue values. */

	static int hue = hue_dark;

	static int sat_main = sat_main_dark;
	static int val_main = val_main_dark;

	static int sat_area = sat_area_dark;
	static int val_area = val_area_dark;

	static int sat_back = sat_back_dark;
	static int val_back = val_back_dark;


	namespace ImGuiEx
	{

		bool CreateHueStyleWindow(bool* close)
		{
			ImGuiStyle& style = ImGui::GetStyle();


			if (!ImGui::Begin("Hue Style", close, ImGuiWindowFlags_::ImGuiWindowFlags_NoDocking))
			{
				ImGui::End();
				return false;
			}

			bool changed = false;

			ImGui::Text("Master Hue");
			ImGui::Text("Hue");
			ImGui::SameLine();
			changed = changed || ImGui::SliderInt("##master hue", &hue, 0, 255);
			ImGui::SameLine();
			if (ImGui::Button("Reset##hue"))
			{
				hue = hue_dark;
				changed = true;
			}
			ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y));

			ImGui::Text("Main color");
			ImGui::Text("Sat");
			ImGui::SameLine();
			changed = changed || ImGui::SliderInt("##main sat", &sat_main, 0, 255);
			ImGui::SameLine();
			if (ImGui::Button("Reset##sat_main"))
			{
				sat_main = sat_main_dark;
				changed = true;
			}
			ImGui::Text("Val");
			ImGui::SameLine();
			changed = changed || ImGui::SliderInt("##main val", &val_main, 0, 255);
			ImGui::SameLine();
			if (ImGui::Button("Reset##val_main"))
			{
				val_main = val_main_dark;
				changed = true;
			}

			ImGui::Text("Area color");
			ImGui::Text("Sat");
			ImGui::SameLine();
			changed = changed || ImGui::SliderInt("##area sat", &sat_area, 0, 255);
			ImGui::SameLine();
			if (ImGui::Button("Reset##sat_area"))
			{
				sat_area = sat_area_dark;
				changed = true;
			}
			ImGui::Text("Val");
			ImGui::SameLine();
			changed = changed || ImGui::SliderInt("##area val", &val_area, 0, 255);
			ImGui::SameLine();
			if (ImGui::Button("Reset##val_area"))
			{
				val_area = val_area_dark;
				changed = true;
			}

			ImGui::Text("Background color");
			ImGui::Text("Sat");
			ImGui::SameLine();
			changed = changed || ImGui::SliderInt("##back sat", &sat_back, 0, 255);
			ImGui::SameLine();
			if (ImGui::Button("Reset##sat_back"))
			{
				sat_back = sat_back_dark;
				changed = true;
			}
			ImGui::Text("Val");
			ImGui::SameLine();
			changed = changed || ImGui::SliderInt("##back val", &val_back, 0, 255);
			ImGui::SameLine();
			if (ImGui::Button("Reset##val_back"))
			{
				val_back = val_back_dark;
				changed = true;
			}

			ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y * 4.0f));

			ImVec2 buttonSize(ImGui::GetContentRegionAvail().x * 0.5f - 3.0f * style.ItemSpacing.x, 0.0f);

			if (ImGui::Button("Light", buttonSize))
			{
				hue = hue_light;

				sat_main = sat_main_light;
				val_main = val_main_light;

				sat_area = sat_area_light;
				val_area = val_area_light;

				sat_back = sat_back_light;
				val_back = val_back_light;

				changed = true;
			}

			ImGui::SameLine();

			if (ImGui::Button("Dark", buttonSize))
			{
				hue = hue_dark;

				sat_main = sat_main_dark;
				val_main = val_main_dark;

				sat_area = sat_area_dark;
				val_area = val_area_dark;

				sat_back = sat_back_dark;
				val_back = val_back_dark;

				changed = true;
			}

			ImGui::End();

			if (changed)
			{
				AdjustStyleFromHue();
			}

			return true;
		}

		void AdjustStyleFromHue()
		{
			ImGuiStyle& style = ImGui::GetStyle();
			//style.WindowRounding = 9.0f;
			//style.FrameRounding = 3.0f;

			ImVec4 col_text = ImColor::HSV(hue / 255.f, 20.f / 255.f, 235.f / 255.f);
			ImVec4 col_main = ImColor::HSV(hue / 255.f, sat_main / 255.f, val_main / 255.f);
			ImVec4 col_back = ImColor::HSV(hue / 255.f, sat_back / 255.f, val_back / 255.f);
			ImVec4 col_area = ImColor::HSV(hue / 255.f, sat_area / 255.f, val_area / 255.f);

			style.Colors[ImGuiCol_Text] = ImVec4(col_text.x, col_text.y, col_text.z, 1.00f);
			style.Colors[ImGuiCol_TextDisabled] = ImVec4(col_text.x, col_text.y, col_text.z, 0.58f);
			style.Colors[ImGuiCol_WindowBg] = ImVec4(col_back.x, col_back.y, col_back.z, 1.00f);
			style.Colors[ImGuiCol_ChildBg] = ImVec4(col_area.x, col_area.y, col_area.z, 0.00f);
			style.Colors[ImGuiCol_Border] = ImVec4(col_text.x, col_text.y, col_text.z, 0.30f);
			style.Colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
			style.Colors[ImGuiCol_FrameBg] = ImVec4(col_area.x, col_area.y, col_area.z, 1.00f);
			style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(col_main.x, col_main.y, col_main.z, 0.68f);
			style.Colors[ImGuiCol_FrameBgActive] = ImVec4(col_main.x, col_main.y, col_main.z, 1.00f);
			style.Colors[ImGuiCol_TitleBg] = ImVec4(col_main.x, col_main.y, col_main.z, 0.45f);
			style.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(col_main.x, col_main.y, col_main.z, 0.35f);
			style.Colors[ImGuiCol_TitleBgActive] = ImVec4(col_main.x, col_main.y, col_main.z, 0.78f);
			style.Colors[ImGuiCol_MenuBarBg] = ImVec4(col_area.x, col_area.y, col_area.z, 0.57f);
			style.Colors[ImGuiCol_ScrollbarBg] = ImVec4(col_area.x, col_area.y, col_area.z, 1.00f);
			style.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(col_main.x, col_main.y, col_main.z, 0.31f);
			style.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(col_main.x, col_main.y, col_main.z, 0.78f);
			style.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(col_main.x, col_main.y, col_main.z, 1.00f);
			style.Colors[ImGuiCol_CheckMark] = ImVec4(col_main.x, col_main.y, col_main.z, 0.80f);
			style.Colors[ImGuiCol_SliderGrab] = ImVec4(col_main.x, col_main.y, col_main.z, 0.24f);
			style.Colors[ImGuiCol_SliderGrabActive] = ImVec4(col_main.x, col_main.y, col_main.z, 1.00f);
			style.Colors[ImGuiCol_Button] = ImVec4(col_main.x, col_main.y, col_main.z, 0.44f);
			style.Colors[ImGuiCol_ButtonHovered] = ImVec4(col_main.x, col_main.y, col_main.z, 0.86f);
			style.Colors[ImGuiCol_ButtonActive] = ImVec4(col_main.x, col_main.y, col_main.z, 1.00f);
			style.Colors[ImGuiCol_Header] = ImVec4(col_main.x, col_main.y, col_main.z, 0.76f);
			style.Colors[ImGuiCol_HeaderHovered] = ImVec4(col_main.x, col_main.y, col_main.z, 0.86f);
			style.Colors[ImGuiCol_HeaderActive] = ImVec4(col_main.x, col_main.y, col_main.z, 1.00f);
			style.Colors[ImGuiCol_ResizeGrip] = ImVec4(col_main.x, col_main.y, col_main.z, 0.20f);
			style.Colors[ImGuiCol_ResizeGripHovered] = ImVec4(col_main.x, col_main.y, col_main.z, 0.78f);
			style.Colors[ImGuiCol_ResizeGripActive] = ImVec4(col_main.x, col_main.y, col_main.z, 1.00f);
			style.Colors[ImGuiCol_PlotLines] = ImVec4(col_text.x, col_text.y, col_text.z, 0.63f);
			style.Colors[ImGuiCol_PlotLinesHovered] = ImVec4(col_main.x, col_main.y, col_main.z, 1.00f);
			style.Colors[ImGuiCol_PlotHistogram] = ImVec4(col_text.x, col_text.y, col_text.z, 0.63f);
			style.Colors[ImGuiCol_PlotHistogramHovered] = ImVec4(col_main.x, col_main.y, col_main.z, 1.00f);
			style.Colors[ImGuiCol_TextSelectedBg] = ImVec4(col_main.x, col_main.y, col_main.z, 0.43f);
			style.Colors[ImGuiCol_PopupBg] = ImVec4(col_area.x, col_area.y, col_area.z, 0.92f);
			style.Colors[ImGuiCol_PopupBg] = ImVec4(col_area.x, col_area.y, col_area.z, 0.72f);
			style.Colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.20f, 0.20f, 0.20f, 0.35f);

			// Color tab-buttons as well.
			style.Colors[ImGuiCol_Tab] = ImLerp(style.Colors[ImGuiCol_Header], style.Colors[ImGuiCol_TitleBgActive], 0.80f);
			style.Colors[ImGuiCol_TabHovered] = style.Colors[ImGuiCol_HeaderHovered];
			style.Colors[ImGuiCol_TabActive] = ImLerp(style.Colors[ImGuiCol_HeaderActive], style.Colors[ImGuiCol_TitleBgActive], 0.60f);
			style.Colors[ImGuiCol_TabUnfocused] = ImLerp(style.Colors[ImGuiCol_Tab], style.Colors[ImGuiCol_TitleBg], 0.80f);
			style.Colors[ImGuiCol_TabUnfocusedActive] = ImLerp(style.Colors[ImGuiCol_TabActive], style.Colors[ImGuiCol_TitleBg], 0.40f);

			style.Colors[ImGuiCol_HeaderHovered] = ImLerp(ImVec4(col_area.x, col_area.y, col_area.z, 0.86f), ImVec4(col_area.x, col_area.y, col_area.z, 0.86f), 0.6f);


			//style.Colors[ImGuiCol_FrameBg] = ImVec4(1.0f, 0.0f, 0.0f, 1.00f);
		}

		void SetDarkMode()
		{
			hue = hue_dark;

			sat_main = sat_main_dark;
			val_main = val_main_dark;

			sat_area = sat_area_dark;
			val_area = val_area_dark;

			sat_back = sat_back_dark;
			val_back = val_back_dark;

			AdjustStyleFromHue();
		}

		void SetLightMode()
		{
			hue = hue_light;

			sat_main = sat_main_light;
			val_main = val_main_light;

			sat_area = sat_area_light;
			val_area = val_area_light;

			sat_back = sat_back_light;
			val_back = val_back_light;

			AdjustStyleFromHue();
		}


	}; // End of namespace ImGuiEx.

}; // End of namespace app.

