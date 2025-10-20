#include "DropdownOverlayState.h"
#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>
#include <map>

#include "OpenComm.h"
#include "app/gui/widgets/Dropdown.h"

namespace app
{



	DropdownOverlayState::DropdownOverlayState(DropdownOverlayStateParams params)
		: m_Params(params)
	{
		m_Selected = ImClamp(params.selected, 0, int32(params.options.size() - 1));
	}

	void DropdownOverlayState::OnEnable(void* usrPtr)
	{
	}

	void DropdownOverlayState::OnDisable(void* usrPtr)
	{
	}

	bool DropdownOverlayState::HandleInput(float64 dt)
	{
		return false;
	}

	void DropdownOverlayState::Tick(float64 dt)
	{
	}

	void DropdownOverlayState::Draw(float64 dt)
	{
	}

	void DropdownOverlayState::Gui(float64 dt)
	{
		using namespace ImGuiEx;

		ImGuiID id = ImGui::GetID(m_Params.title.c_str());

		if (!m_PopupOpen)
		{
			m_PopupOpen = true;
			ImGui::OpenPopup(id);
		}



		core::Window& window = OpenComm::Window();
		ImGuiStyle& style = ImGui::GetStyle();

		// Construct the pop-up window.
		if (ImGui::BeginPopupModal(m_Params.title.c_str(), nullptr,
			ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize))
		{

			// Focus on text field automatically.
			if (ImGui::IsWindowAppearing())
			{
				ImGui::SetKeyboardFocusHere();
			}

			// Create the dropdown label.
			if (!m_Params.dropdownLabel.empty())
			{
				ImGui::Text(m_Params.dropdownLabel.c_str());
				ImGui::SameLine(0.0f, style.ItemSpacing.x);
			}

			// Create the dropdown.
			if (Dropdown(m_Params.options, m_Selected))
			{

			}

			// Button spacing.
			ImGuiStyle style = ImGui::GetStyle();
			string okText("Continue");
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
				m_Params.onContinue(m_Selected, m_Params.options);
				ImGui::CloseCurrentPopup();
				OpenComm::StateMachine().RemoveState<DropdownOverlayState>(nullptr);
			}

			ImGui::SameLine(0.0f, buttonSpacing);
			if (ImGui::Button(cancelText.c_str()) || ImGui::IsKeyPressed(ImGuiKey::ImGuiKey_Escape))
			{
				m_Params.onCancel();
				ImGui::CloseCurrentPopup();
				OpenComm::StateMachine().RemoveState<DropdownOverlayState>(nullptr);
			}

			ImGui::EndPopup();
		}
	}

}; // End of namespace app.