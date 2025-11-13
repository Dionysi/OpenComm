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
					ImGui::SetNextItemWidth(-FLT_MIN);						// fill remaining width
					bool changed = ImGui::SliderInt("##v", v, 0, 255);      // unique IDs per row via PushID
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



		inline float32 Clamp01(float32 x)
		{
			return x < 0.0f ? 0.0f : (x > 1.0f ? 1.0f : x);
		}

		inline float32 Wrap01(float32 h)
		{
			h = std::fmod(h, 1.0f);
			return (h < 0.0f) ? h + 1.0f : h;
		}

		inline ImVec4 Hsv(float32 h, float32 s, float32 v, float32 a = 1.0f)
		{
			ImColor c = ImColor::HSV(Wrap01(h), Clamp01(s), Clamp01(v));
			ImVec4 out = c.Value;
			out.w = Clamp01(a);
			return out;
		}

		inline uint32 PackImU32(const ImVec4& c)
		{
			int r = (int)std::roundf(c.x * 255.0f);
			int g = (int)std::roundf(c.y * 255.0f);
			int b = (int)std::roundf(c.z * 255.0f);
			int a = (int)std::roundf(c.w * 255.0f);
			return IM_COL32(r, g, b, a);
		}

		// sRGB luminance (for contrast decisions)
		inline float32 SrgbToLinear(float32 u)
		{
			return (u <= 0.04045f) ? (u / 12.92f) : std::pow((u + 0.055f) / 1.055f, 2.4f);
		}

		inline float32 RelLuma(const ImVec4& c)
		{
			float32 r = SrgbToLinear(c.x);
			float32 g = SrgbToLinear(c.y);
			float32 b = SrgbToLinear(c.z);
			return 0.2126f * r + 0.7152f * g + 0.0722f * b;
		}

		inline ImVec4 Mix(const ImVec4& a, const ImVec4& b, float32 t)
		{
			return ImVec4(a.x + (b.x - a.x) * t,
				a.y + (b.y - a.y) * t,
				a.z + (b.z - a.z) * t,
				a.w + (b.w - a.w) * t);
		}

		inline void RgbToHsv(const ImVec4& rgb, float32& h, float32& s, float32& v)
		{
			ImGui::ColorConvertRGBtoHSV(rgb.x, rgb.y, rgb.z, h, s, v);
		}

		inline ImVec4 ModSV(const ImVec4& rgb, float32 sMul, float32 vMul)
		{
			float32 h, s, v; RgbToHsv(rgb, h, s, v);
			return Hsv(h, s * sMul, v * vMul, 1.0f);
		}

		std::vector<uint32> GeneratePalette(const GuiStyleValues& values)
		{
			// Seed colors (0..1)
			ImVec4 mainRgb = Hsv(values.hueMain / 255.0f, values.satMain / 255.0f, values.valMain / 255.0f, 1.0f);
			ImVec4 areaRgb = Hsv(values.hueArea / 255.0f, values.satArea / 255.0f, values.valArea / 255.0f, 1.0f);
			ImVec4 backRgb = Hsv(values.hueBack / 255.0f, values.satBack / 255.0f, values.valBack / 255.0f, 1.0f);

			// Theme-aware adjustments
			float32 backL = RelLuma(backRgb);
			float32 sMain, vMain, hMain;
			RgbToHsv(mainRgb, hMain, sMain, vMain);

			// Normalize saturation/value for charts (avoid too pale/dark)
			float32 sBase = Clamp01(std::max(0.45f, sMain));
			float32 vBase = Clamp01((backL > 0.5f) ? std::min(vMain * 0.95f, 0.90f)  // on light bg, slightly darker
				: std::max(vMain * 1.10f, 0.70f)); // on dark bg, slightly brighter

			// Qualitative hue wheel around main (7 colors)
			const float32 deg = 1.0f / 360.0f;
			float32 hs[7] =
			{
				hMain + 0.0f * deg,
				hMain + 30.0f * deg,
				hMain - 30.0f * deg,
				hMain + 150.0f * deg,
				hMain - 150.0f * deg,
				hMain + 60.0f * deg,
				hMain - 60.0f * deg,
			};

			std::vector<uint32> out;
			out.reserve(10);

			// Build 7 categorical swatches
			for (int i = 0; i < 7; ++i)
			{
				// slight per-index tweaks to avoid identical SV across neighbors
				float32 s = Clamp01(sBase * (1.00f + ((i % 2) ? 0.05f : -0.05f)));
				float32 v = Clamp01(vBase * (1.00f + ((i % 3) == 0 ? 0.06f : -0.04f)));
				ImVec4 c = Hsv(hs[i], s, v, 1.0f);
				out.push_back(PackImU32(c));
			}

			// Three neutrals: from area/background toward text-like contrast
			ImVec4 lightNeutral = Mix(areaRgb, ImVec4(1, 1, 1, 1), 0.75f);
			ImVec4 midNeutral = Mix(areaRgb, backRgb, 0.35f);
			ImVec4 darkNeutral = Mix(backRgb, ImVec4(0, 0, 0, 1), 0.65f);

			// Ensure neutrals have sensible luminance steps relative to background
			if (backL > 0.5f)
			{
				// light UI → push neutrals downward a bit
				lightNeutral = ModSV(lightNeutral, 0.6f, 0.95f);
				midNeutral = ModSV(midNeutral, 0.7f, 0.80f);
				darkNeutral = ModSV(darkNeutral, 0.8f, 0.55f);
			}
			else
			{
				// dark UI → push neutrals upward a bit
				lightNeutral = ModSV(lightNeutral, 0.5f, 1.10f);
				midNeutral = ModSV(midNeutral, 0.6f, 0.90f);
				darkNeutral = ModSV(darkNeutral, 0.7f, 0.70f);
			}

			out.push_back(PackImU32(lightNeutral));
			out.push_back(PackImU32(midNeutral));
			out.push_back(PackImU32(darkNeutral));

			// Keep exactly 10
			if (out.size() > 10) out.resize(10);
			return out;
		}


	}; // End of namespace ImGuiEx.

}; // End of namespace app.

