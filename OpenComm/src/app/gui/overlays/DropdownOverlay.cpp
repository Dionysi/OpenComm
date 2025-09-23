#include "DropdownOverlay.h"
#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>
#include <map>
#include "OpenComm.h"

#include "app/gui/widgets/Dropdown.h"

namespace app
{

	namespace ImGuiEx
	{

		struct DropdownOverlayInternalParams
		{
			/*
			* Indicates if the pop-up window should be opened.
			*/
			bool openPopup = false;
			/*
			* Currently selected option.
			*/
			int32 selected;

		};

		std::map<ImGuiID, DropdownOverlayInternalParams> dropdownOverlayInternal;

		void DropdownOverlay(string title, const DropdownOverlayParams& params)
		{

			ImGuiID id = ImGui::GetID(title.c_str());

			// Add params for popup if not yet existing.
			if (dropdownOverlayInternal.find(id) == dropdownOverlayInternal.end())
			{
				dropdownOverlayInternal[id] = {};
			}
			// Open the popup if not yet open.
			if (!dropdownOverlayInternal[id].openPopup)
			{
				dropdownOverlayInternal[id].openPopup = true;
				dropdownOverlayInternal[id].selected = ImClamp(params.selected, 0, (int32)params.options.size());

				ImGui::OpenPopup(title.c_str());
			}


			core::Window& window = OpenComm::GetWindow();
			ImGuiStyle& style = ImGui::GetStyle();

			// Construct the pop-up window.
			if (ImGui::BeginPopupModal(title.c_str(), nullptr,
				ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize))
			{

				// Focus on text field automatically.
				if (ImGui::IsWindowAppearing())
				{
					ImGui::SetKeyboardFocusHere();
				}

				// Create the dropdown label.
				if (!params.dropdownLabel.empty())
				{
					ImGui::Text(params.dropdownLabel.c_str());
					ImGui::SameLine(0.0f, style.ItemSpacing.x);
				}

				// Create the dropdown.
				if (Dropdown(params.options, dropdownOverlayInternal[id].selected))
				{

				}

				// Button spacing.
				ImGuiStyle style = ImGui::GetStyle();
				string okText("OK");
				string cancelText("Cancel");
				float32 buttonWidths = ImGui::CalcTextSize(okText.c_str()).x + ImGui::CalcTextSize(cancelText.c_str()).x +
					style.FramePadding.x * 4.0f;

				float32 contentWidth = ImGui::GetContentRegionAvail().x;
				float32 buttonSpacing = (contentWidth - buttonWidths) / 3.0f;

				// Buttons.
				ImGui::Separator();
				ImGui::SetCursorPosX(buttonSpacing);
				if (ImGui::Button(okText.c_str()) || (ImGui::IsKeyPressed(ImGuiKey::ImGuiKey_Enter)))
				{
					params.onOK(dropdownOverlayInternal[id].selected, params.options);

					// Erase current popup window from the internal state.
					dropdownOverlayInternal.erase(id);

					// Close the current popup.
					ImGui::CloseCurrentPopup();
				}

				ImGui::SameLine(0.0f, buttonSpacing);
				if (ImGui::Button(cancelText.c_str()) || ImGui::IsKeyPressed(ImGuiKey::ImGuiKey_Escape))
				{

					// Call the cancel callback function.
					params.onCancel();

					// Erase current popup window from the internal state.
					dropdownOverlayInternal.erase(id);

					// Close the current popup.
					ImGui::CloseCurrentPopup();
				}

				ImGui::EndPopup();
			}
		}

	}; // End of namespace ImGuiEx.

}; // End of namespace app.