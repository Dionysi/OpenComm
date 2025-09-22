#include "TextInputOverlay.h"
#include <map>

#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>
#include "OpenComm.h"

namespace app
{

	namespace ImGuiEx
	{
		struct InputTextOverlayInternalParams
		{
			/*
			* Stores for each of the pop-ups if the window should be opened.
			*/
			bool openPopup = false;
			/*
			* Stores the text for trhe input text field.
			*/
			std::string buffer;
		};

		std::map<ImGuiID, InputTextOverlayInternalParams> inputOverlayInternal;

		void InputTextOverlay(string title, const InputTextOverlayParams& params)
		{
			ImGuiID id = ImGui::GetID(title.c_str());

			// Add params for popup if not yet existing.
			if (inputOverlayInternal.find(id) == inputOverlayInternal.end())
			{
				inputOverlayInternal[id] = {};
			}
			// Open the popup if not yet open.
			if (!inputOverlayInternal[id].openPopup)
			{
				inputOverlayInternal[id].openPopup = true;

				inputOverlayInternal[id].buffer.clear();
				inputOverlayInternal[id].buffer.reserve(params.maxInputLength + 1);

				inputOverlayInternal[id].buffer = params.text;
				inputOverlayInternal[id].buffer.reserve(params.maxInputLength + 1);
				//std::copy(params.text.begin(), params.text.end(), inputOverlayInternal[id].buffer.begin());

				ImGui::OpenPopup(title.c_str());
			}


			core::Window& window = OpenComm::GetWindow();

			// Construct the pop-up window.
			if (ImGui::BeginPopupModal(title.c_str(), nullptr,
				ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize))
			{

				// Focus on text field automatically.
				if (ImGui::IsWindowAppearing())
				{
					ImGui::SetKeyboardFocusHere();
				}

				// Create input text field.
				ImGui::Text(params.inputTextLabel.c_str());
				ImGui::SameLine();

				ImGui::InputText("##popup_input_text", (char*)inputOverlayInternal[id].buffer.c_str(), inputOverlayInternal[id].buffer.capacity());


				// Check if input string is empty for enabling/disabling continue button.
				bool stringEmpty = inputOverlayInternal[id].buffer[0] == '\0';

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
				ImGui::BeginDisabled(stringEmpty);
				if (ImGui::Button(okText.c_str()) || (ImGui::IsKeyPressed(ImGuiKey::ImGuiKey_Enter) && !stringEmpty))
				{
					// Resize string and pass to callback function.
					uint64 len = std::strlen(inputOverlayInternal[id].buffer.c_str());
					string name(len, '\0');
					std::copy(inputOverlayInternal[id].buffer.data(), inputOverlayInternal[id].buffer.data() + len, name.begin());
					params.onOK(name);

					// Erase current popup window from the internal state.
					inputOverlayInternal.erase(id);

					// Close current popup.
					ImGui::CloseCurrentPopup();

				}
				ImGui::EndDisabled();

				ImGui::SameLine(0.0f, buttonSpacing);
				if (ImGui::Button(cancelText.c_str()) || ImGui::IsKeyPressed(ImGuiKey::ImGuiKey_Escape))
				{

					// Call the cancel callback function.
					params.onCancel();

					// Erase current popup window from the internal state.
					inputOverlayInternal.erase(id);

					// Close the current popup.
					ImGui::CloseCurrentPopup();
				}

				ImGui::EndPopup();
			}
		}


	}; // End of namespace ImGuiEx.

}; // End of namespace app.