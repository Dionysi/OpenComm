#include "GuiHeader.h"
#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>

void app::ImGuiEx::Header(string text, float32 contentWidth, float32 vscale)
{
	ImGuiStyle& style = ImGui::GetStyle();
	ImDrawList* drawlist = ImGui::GetCurrentWindow()->DrawList;

	// Spacing before header.
	ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y * 2.0f));

	float32 textHeight = ImGui::GetTextLineHeight() * vscale;

	// Draw text with background.
	drawlist->AddRectFilled(ImGui::GetCursorScreenPos(), ImGui::GetCursorScreenPos() + ImVec2(contentWidth, textHeight + style.FramePadding.y * 2.0f),
		ImGui::GetColorU32(ImGuiCol_FrameBgHovered), style.FrameRounding);
	drawlist->AddText(ImGui::GetFont(), textHeight, ImGui::GetCursorScreenPos() + style.FramePadding, ImGui::GetColorU32(ImGuiCol_Text), text.c_str());
	// Register header size with imgui.
	ImGui::ItemSize(ImVec2(contentWidth, textHeight + style.FramePadding.y * 2.0f));


	// Spacing after header.
	ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y * 1.0f));
}
