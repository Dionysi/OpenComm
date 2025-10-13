#include "ConfigGui.h"
#include "OpenComm.h"
#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>

#include "app/gui/GuiStyle.h"
#include "app/gui/GuiHeader.h"
#include <core/debug/Log.h>

namespace app
{

	namespace ImGuiEx
	{
		struct CreateConfigGuiParams
		{
			// Selected properties to display.
			int32 propertiesIndex = 0;

			// Indicates if the user was changing the gui appearance in the previous frame.
			bool isChangingAppearance = false;

		} configGuiParams;

		// Construct the GUI for the ai properties.
		void GeneralConfigGui(Config& cnfg)
		{

			float32 contentWidth = ImGui::GetContentRegionAvail().x;
			ImGuiStyle& style = ImGui::GetStyle();

			ImGui::BeginGroup();
			ImGui::Text("Application version: " OCM_VERSION_STR);
			ImGui::EndGroup();


			Header("Python", contentWidth, 1.25f);

			string pythonHomeStr("Python home");
			float32 pythonLabelWidth = ImGui::CalcTextSize(pythonHomeStr.c_str()).x;

			// Python home (where the dlls can be found).
			ImGui::BeginGroup();
			ImGui::Text("Python home");
			ImGui::SetNextItemWidth(contentWidth - pythonLabelWidth - style.ItemSpacing.x * 1.0f);
			ImGui::SameLine(pythonLabelWidth + style.ItemSpacing.x * 1.0f);
			ImGuiInputTextFlags flags = ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_EscapeClearsAll;
			if (ImGui::InputText("##python_home_input", cnfg.pythonHome.data(), cnfg.pythonHome.capacity(), flags))
			{
				cnfg.SaveToDisk();
			}
			ImGui::EndGroup();

			if (ImGui::IsItemHovered())
			{
				ImGui::SetTooltip(
					"Path where we may find the Python.dlls on the user's device.\n"
					"Leave empty whenever Python was added to the system path.\n"
					"Application requires restart for changes to take effect.");
			}
		}

		// Construct GUI for changing gui appearance.
		void AppearanceConfigGui(Config& cnfg)
		{
			// When returns true, user is interacting with the gui.
			if (CreateHueStyleGui(cnfg.guiStyle))
			{

				SetStyleColors(cnfg.guiStyle);
				configGuiParams.isChangingAppearance = true;
			}
			else
			{
				// Otherwise, we check if the user just finished interacting with the gui.
				if (configGuiParams.isChangingAppearance)
				{
					// Try to save to disk, only update state on success.
					// Otherwise try again on next tick.
					if (cnfg.SaveToDisk())
					{
						configGuiParams.isChangingAppearance = false;
					}
				}
			}

		}


		void CreateConfigGui(bool* open)
		{
			if (!ImGui::Begin("Configuration settings", open))
			{
				ImGui::End();
				return;
			}

			// Retrieve the global configuration state.
			Config& cnfg = OpenComm::Config();
			static const char* options[] = { "General", "Appearance" };

			// Construct configuration window.

			ImGuiTableFlags tableFlags = ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_SizingStretchSame;
			if (!ImGui::BeginTable("#config_table", 2, tableFlags, ImVec2(-FLT_MIN, -FLT_MIN)))
			{
				ImGui::End();
				return;
			}

			// Define columns: fixed left, stretch right
			ImGui::TableSetupColumn("Left", ImGuiTableColumnFlags_WidthFixed, 220.0f);
			ImGui::TableSetupColumn("Right", ImGuiTableColumnFlags_WidthStretch);

			// Create the first row.
			ImGui::TableNextRow();

			// Scrollable left list for selecting what properties to adjust.
			ImGui::TableSetColumnIndex(0);
			{
				ImGui::BeginChild("left_list", ImVec2(0, 0), ImGuiChildFlags_Border);
				for (int32 i = 0; i < IM_ARRAYSIZE(options); ++i)
				{
					ImGuiSelectableFlags selectableFlags = ImGuiSelectableFlags_AllowDoubleClick;


					if (ImGui::Selectable(options[i], configGuiParams.propertiesIndex == i, selectableFlags, ImVec2(0, 0)))
					{
						configGuiParams.propertiesIndex = i;
					}
				}
				ImGui::EndChild();
			}

			// Create the properties GUI.
			ImGui::TableSetColumnIndex(1);
			{
				ImGui::BeginChild("right_panel", ImVec2(0, 0), ImGuiChildFlags_Border);

				switch (configGuiParams.propertiesIndex)
				{
				case 0:	// AI options.
				{
					GeneralConfigGui(cnfg);
					break;
				}
				case 1:	// Style options.
				{
					AppearanceConfigGui(cnfg);
					break;
				}
				}

				ImGui::EndChild();
			}

			ImGui::EndTable();
			ImGui::End();

		} // End of CreateConfigGui.

	}; // End of namespace ImGuiEx.

}; // End of namespace app.