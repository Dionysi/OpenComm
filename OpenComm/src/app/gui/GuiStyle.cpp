#include "GuiStyle.h"


#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>
#include "app/gui/GuiHeader.h"

namespace app
{

	namespace ImGuiEx
	{

		GuiStyleValues lightProfile
		{
			140,		// Hue text
			20,			// Sat text
			235,		// Val text

			140,		// Hue main
			255,		// Sat main
			255,		// Val main

			140,		// Hue area
			124,		// Sat area
			100,		// Val area

			140,		// Hue background
			59,			// Sat background,
			20			// Val background
		};

		GuiStyleValues darkProfile
		{
			140,		// Hue text
			20,			// Sat text
			235,		// Val text

			140,		// Hue main
			200,		// Sat main
			220,		// Val main

			140,		// Hue area
			255,		// Sat area
			65,			// Val area

			140,		// Hue background
			59,			// Sat background,
			20			// Val background
		};


		/*
		* Construct the GUI for one color value.
		* @param[in] header				Header text to display above the table.
		* @param[in] lwidth				Label width (size for left column).
		* @param[in] cwidth				Total content width.
		* @param[in, out] hue			Hue value.
		* @param[in, out] sat			Saturation value.
		* @param[in, out] val			Color value.
		* @returns						True if the user interacted with any of the sliders.
		*/
		bool CreateColorGui(string header, float32 lwidth, float32 cwidth, int32& hue, int32& sat, int32& val)
		{
			// Setup lambda for creating a row.
			auto Row = [](const char* label, int* v)
				{
					ImGui::PushID(label);
					ImGui::TableNextRow();

					ImGui::TableSetColumnIndex(0);
					ImGui::AlignTextToFramePadding();
					ImGui::TextUnformatted(label);

					ImGui::TableSetColumnIndex(1);
					ImGui::SetNextItemWidth(-FLT_MIN);            // fill remaining width
					bool changed = ImGui::SliderInt("##v", v, 0, 255);    // unique IDs per row via PushID
					ImGui::PopID();

					return changed;
				};


			// Retrieve gui style.
			ImGuiStyle& style = ImGui::GetStyle();

			Header(header, cwidth);
			if (!ImGui::BeginTable(header.c_str(), 2, ImGuiTableFlags_SizingStretchSame)) return false;

			ImGui::TableSetupColumn("labels", ImGuiTableColumnFlags_WidthFixed, lwidth + style.FramePadding.x * 2.0f);
			ImGui::TableSetupColumn("sliders", ImGuiTableColumnFlags_WidthStretch);

			bool changed = false;

			changed |= Row("hue", &hue);
			changed |= Row("saturation", &sat);
			changed |= Row("value", &val);


			ImGui::EndTable();


			return changed;
		}

		bool CreateHueStyleGui(GuiStyleValues& styleValues)
		{
			ImGuiStyle& style = ImGui::GetStyle();
			float32 cwidth = ImGui::GetContentRegionAvail().x;

			string hueStr("hue");
			string satStr("staturation");
			string valStr("value");


			float32 lwidth = ImMax(ImGui::CalcTextSize(hueStr.c_str()).x, ImGui::CalcTextSize(satStr.c_str()).x);
			lwidth = ImMax(lwidth, ImGui::CalcTextSize(valStr.c_str()).x);
			lwidth + style.FramePadding.x * 2.0f + style.ItemSpacing.x * 2.0f;

			bool changed = false;
			
			changed |= CreateColorGui("Text color", lwidth, cwidth, styleValues.hueText, styleValues.satText, styleValues.valText);
			changed |= CreateColorGui("Main color", lwidth, cwidth, styleValues.hueMain, styleValues.satMain, styleValues.valMain);
			changed |= CreateColorGui("Area color", lwidth, cwidth, styleValues.hueArea, styleValues.satArea, styleValues.valArea);
			changed |= CreateColorGui("Background color", lwidth, cwidth, styleValues.hueBack, styleValues.satBack, styleValues.valBack);


			// Create buttons for setting dark and light mode.
			string lightProfileText("Light profile");
			string darkProfileText("Dark profile");

			float32 buttonWidth = style.FramePadding.x * 2.0f + ImMax(ImGui::CalcTextSize(lightProfileText.c_str()).x, ImGui::CalcTextSize(darkProfileText.c_str()).x);

			float32 buttonSpacing = (cwidth - 2.0f * buttonWidth) / 3.0f;
			ImGui::SetCursorPosX(buttonSpacing);
			if (ImGui::Button(lightProfileText.c_str(), ImVec2(buttonWidth, 0.0f)))
			{
				styleValues = GuiStyleValues(lightProfile);
				changed |= true;
			}
			ImGui::SameLine(0.0f, buttonSpacing);
			if (ImGui::Button(darkProfileText.c_str(), ImVec2(buttonWidth, 0.0f)))
			{
				styleValues = GuiStyleValues(darkProfile);
				changed |= true;
			}

			return changed;
		}

		void SetStyleColors(const GuiStyleValues& styleValues)
		{
			ImGuiStyle& style = ImGui::GetStyle();
			style.WindowRounding = 9.0f;
			style.FrameRounding = 3.0f;

			ImVec4 textColor = ImColor::HSV(styleValues.hueText / 255.f, styleValues.satText / 255.f, styleValues.valText / 255.f);
			ImVec4 mainColor = ImColor::HSV(styleValues.hueMain / 255.f, styleValues.satMain / 255.f, styleValues.valMain / 255.f);
			ImVec4 areaColor = ImColor::HSV(styleValues.hueArea / 255.f, styleValues.satArea / 255.f, styleValues.valArea / 255.f);
			ImVec4 backgroundColor = ImColor::HSV(styleValues.hueBack / 255.f, styleValues.satBack / 255.f, styleValues.valBack / 255.f);

			style.Colors[ImGuiCol_Text] = ImVec4(textColor.x, textColor.y, textColor.z, 1.00f);
			style.Colors[ImGuiCol_TextDisabled] = ImVec4(textColor.x, textColor.y, textColor.z, 0.58f);
			style.Colors[ImGuiCol_WindowBg] = ImVec4(backgroundColor.x, backgroundColor.y, backgroundColor.z, 1.00f);
			style.Colors[ImGuiCol_ChildBg] = ImVec4(areaColor.x, areaColor.y, areaColor.z, 0.00f);
			style.Colors[ImGuiCol_Border] = ImVec4(textColor.x, textColor.y, textColor.z, 0.30f);
			style.Colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
			style.Colors[ImGuiCol_FrameBg] = ImVec4(areaColor.x, areaColor.y, areaColor.z, 1.00f);
			style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(mainColor.x, mainColor.y, mainColor.z, 0.68f);
			style.Colors[ImGuiCol_FrameBgActive] = ImVec4(mainColor.x, mainColor.y, mainColor.z, 1.00f);
			style.Colors[ImGuiCol_TitleBg] = ImVec4(mainColor.x, mainColor.y, mainColor.z, 0.45f);
			style.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(mainColor.x, mainColor.y, mainColor.z, 0.35f);
			style.Colors[ImGuiCol_TitleBgActive] = ImVec4(mainColor.x, mainColor.y, mainColor.z, 0.78f);
			style.Colors[ImGuiCol_MenuBarBg] = ImVec4(areaColor.x, areaColor.y, areaColor.z, 0.57f);
			style.Colors[ImGuiCol_ScrollbarBg] = ImVec4(areaColor.x, areaColor.y, areaColor.z, 1.00f);
			style.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(mainColor.x, mainColor.y, mainColor.z, 0.31f);
			style.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(mainColor.x, mainColor.y, mainColor.z, 0.78f);
			style.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(mainColor.x, mainColor.y, mainColor.z, 1.00f);
			style.Colors[ImGuiCol_CheckMark] = ImVec4(mainColor.x, mainColor.y, mainColor.z, 0.80f);
			style.Colors[ImGuiCol_SliderGrab] = ImVec4(mainColor.x, mainColor.y, mainColor.z, 0.24f);
			style.Colors[ImGuiCol_SliderGrabActive] = ImVec4(mainColor.x, mainColor.y, mainColor.z, 1.00f);
			style.Colors[ImGuiCol_Button] = ImVec4(mainColor.x, mainColor.y, mainColor.z, 0.44f);
			style.Colors[ImGuiCol_ButtonHovered] = ImVec4(mainColor.x, mainColor.y, mainColor.z, 0.86f);
			style.Colors[ImGuiCol_ButtonActive] = ImVec4(mainColor.x, mainColor.y, mainColor.z, 1.00f);
			style.Colors[ImGuiCol_Header] = ImVec4(mainColor.x, mainColor.y, mainColor.z, 0.76f);
			style.Colors[ImGuiCol_HeaderHovered] = ImVec4(mainColor.x, mainColor.y, mainColor.z, 0.86f);
			style.Colors[ImGuiCol_HeaderActive] = ImVec4(mainColor.x, mainColor.y, mainColor.z, 1.00f);
			style.Colors[ImGuiCol_ResizeGrip] = ImVec4(mainColor.x, mainColor.y, mainColor.z, 0.20f);
			style.Colors[ImGuiCol_ResizeGripHovered] = ImVec4(mainColor.x, mainColor.y, mainColor.z, 0.78f);
			style.Colors[ImGuiCol_ResizeGripActive] = ImVec4(mainColor.x, mainColor.y, mainColor.z, 1.00f);
			style.Colors[ImGuiCol_PlotLines] = ImVec4(textColor.x, textColor.y, textColor.z, 0.63f);
			style.Colors[ImGuiCol_PlotLinesHovered] = ImVec4(mainColor.x, mainColor.y, mainColor.z, 1.00f);
			style.Colors[ImGuiCol_PlotHistogram] = ImVec4(textColor.x, textColor.y, textColor.z, 0.63f);
			style.Colors[ImGuiCol_PlotHistogramHovered] = ImVec4(mainColor.x, mainColor.y, mainColor.z, 1.00f);
			style.Colors[ImGuiCol_TextSelectedBg] = ImVec4(mainColor.x, mainColor.y, mainColor.z, 0.43f);
			style.Colors[ImGuiCol_PopupBg] = ImVec4(areaColor.x, areaColor.y, areaColor.z, 0.92f);
			style.Colors[ImGuiCol_PopupBg] = ImVec4(areaColor.x, areaColor.y, areaColor.z, 0.72f);
			style.Colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.20f, 0.20f, 0.20f, 0.35f);

			// Color tab-buttons as well.
			style.Colors[ImGuiCol_Tab] = ImLerp(style.Colors[ImGuiCol_Header], style.Colors[ImGuiCol_TitleBgActive], 0.80f);
			style.Colors[ImGuiCol_TabHovered] = style.Colors[ImGuiCol_HeaderHovered];
			style.Colors[ImGuiCol_TabActive] = ImLerp(style.Colors[ImGuiCol_HeaderActive], style.Colors[ImGuiCol_TitleBgActive], 0.60f);
			style.Colors[ImGuiCol_TabUnfocused] = ImLerp(style.Colors[ImGuiCol_Tab], style.Colors[ImGuiCol_TitleBg], 0.80f);
			style.Colors[ImGuiCol_TabUnfocusedActive] = ImLerp(style.Colors[ImGuiCol_TabActive], style.Colors[ImGuiCol_TitleBg], 0.40f);

			style.Colors[ImGuiCol_HeaderHovered] = ImLerp(ImVec4(areaColor.x, areaColor.y, areaColor.z, 0.86f), ImVec4(areaColor.x, areaColor.y, areaColor.z, 0.86f), 0.6f);
		}

		void SetDarkMode(GuiStyleValues& styleValues)
		{
			styleValues = GuiStyleValues(darkProfile);
		}

		void SetLightMode(GuiStyleValues& styleValues)
		{
			styleValues = GuiStyleValues(lightProfile);
		}


	}; // End of namespace ImGuiEx.

}; // End of namespace app.

