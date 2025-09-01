#include "TimespanAnnotationLayer.h"

#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>


namespace app
{

	namespace ImGuiEx
	{
		TimespanAnnotationLayer::TimespanAnnotationLayer()
		{

		}

		void TimespanAnnotationLayer::DrawGuiInternal(ImDrawList* drawlist, AnnotationGuiCtx& ctx, ImRect bb, uint32 layerIndex, uint32 actorID)
		{
			ImGuiID id = ImGui::GetID("##timespan_annotation_layer");

			if (!ImGui::ItemAdd(bb, id)) return;

			ImRect buttonbb(bb.Min + ImVec2(bb.GetWidth(), 0.0f) * 0.25f, bb.Max - ImVec2(bb.GetWidth(), 0.0f) * 0.25f);

			ImGuiButtonFlags bflags = ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_PressedOnClickReleaseAnywhere;
			bool hovered, held;
			bool pressed = ImGui::ButtonBehavior(buttonbb, id, &hovered, &held, bflags);

			if (hovered)
			{
				ImGuiWindow* window = ImGui::GetCurrentWindow();
				ImDrawList* drawlist = window->DrawList;
				ImGuiStyle& style = ImGui::GetStyle();

				drawlist->AddRectFilled(buttonbb.Min, buttonbb.Max, 0x44FFFFFF, style.FrameRounding);
			}

			if (pressed || held)
			{
				ImGuiWindow* window = ImGui::GetCurrentWindow();
				ImDrawList* drawlist = window->DrawList;
				ImGuiStyle& style = ImGui::GetStyle();

				drawlist->AddRectFilled(buttonbb.Min, buttonbb.Max, 0xBBFFFFFF, style.FrameRounding);

				//ImGui::MarkItemEdited(id);
				ImGui::SetActiveID(id, window);
			}

		}



	}; // End of namespace ImGuiEx.

}; // End of namespace app.