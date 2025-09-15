#include "LabelOverviewGui.h"
#include <ImGui/imgui.h>
#include "app/gui/widgets/ReorderList.h"
#include <core/debug/Log.h>

namespace app
{

	namespace ImGuiEx
	{


		void CreateLabelOverviewGui(const std::vector<string> options, LabelOverviewGuiParams& params)
		{

			// Construct a new window for creating the project overview.
			if (ImGui::Begin("Project labels overview", params.displayWindow))
			{
				ImGuiIO& io = ImGui::GetIO();
				core::Debug::Log("mouse  (%f, %f)", io.MousePos.x, io.MousePos.y);

				ImGuiEx::ReorderListParams reorderListParams
				{
					[&](int32 a, int32 b)			// onItemSwap
					{
						params.onItemMove(a, b);
					},
					[&](int32 a)					// onItemDelete
					{
						params.onItemDelete(a);
					},
					[&](int32 a)					// onItemModify
					{
						params.onItemModify(a);
					}
				};

				ImGuiEx::ReorderList(options, reorderListParams);

				// Add button for adding new label.
				ImVec2 wpos = ImGui::GetCursorScreenPos();
				ImVec2 avail = ImGui::GetContentRegionAvail();

				core::Debug::Log("button (%f, %f)\n\n", wpos.x, wpos.y);

				if (ImGui::Button("New Label", ImVec2(avail.x, 0.0f)))
				{
					params.onItemAdd();
				}

			}

			ImGui::End();
		}

	}; // End of namespace ImGuiEx.

}; // End of namespace app.