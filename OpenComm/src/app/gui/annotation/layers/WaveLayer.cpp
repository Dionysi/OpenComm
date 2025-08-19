#include "WaveLayer.h"
#include <ImGui/imgui_internal.h>

namespace app
{

	namespace ImGuiEx
	{
		WaveLayer::WaveLayer()
		{

		}

		void WaveLayer::DrawGui(ImDrawList* drawlist, AnnotationGuiCtx& ctx)
		{
			ImGuiIO& io = ImGui::GetIO();
			ImGuiStyle& style = ImGui::GetStyle();

			ImVec2 canvasPos = ImGui::GetCursorScreenPos();
			ImVec2 canvasSize = ImGui::GetContentRegionAvail();

			ImRect contentRect{ canvasPos, { canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y} };
			drawlist->AddRectFilled
			(
				contentRect.Min, contentRect.Max,
				0xFFFF00FF,
				style.FrameRounding
			);



		}

		bool WaveLayer::OnInteraction(AnnotationGuiCtx& ctx)
		{
			return false;
		}


	}; // End of namespace ImGuiEx.

}; // End of namespace app.