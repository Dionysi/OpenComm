#include "UnsavedChangesOverlayState.h"
#include <ImGui/imgui.h>
#include "app/gui/widgets/InputTextBox.h" 
#include <OpenComm.h>

namespace app
{



	UnsavedChangesOverlayState::UnsavedChangesOverlayState(UnsavedChangesOverlayStateParams params)
		: m_Params(params)
	{
	}

	void UnsavedChangesOverlayState::OnEnable(void* usrPtr)
	{

	}

	void UnsavedChangesOverlayState::OnDisable(void* usrPtr)
	{
	}

	bool UnsavedChangesOverlayState::HandleInput(float64 dt)
	{


		// Swallow input for other states.
		return true;
	}

	void UnsavedChangesOverlayState::Tick(float64 dt)
	{
	}

	void UnsavedChangesOverlayState::Draw(float64 dt)
	{
	}

	void UnsavedChangesOverlayState::Gui(float64 dt)
	{
		using namespace ImGuiEx;

		ImGuiID id = ImGui::GetID(m_Params.title.c_str());

		if (!m_PopupOpen)
		{
			m_PopupOpen = true;
			ImGui::OpenPopup(id);
		}


		if (ImGui::BeginPopupModal(m_Params.title.c_str(), nullptr,
			ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize))
		{
			ImVec2 textBoxSize(192.0f * OpenComm::Window().m_ContentScaleX,
				108.0f * OpenComm::Window().m_ContentScaleY);

			ImGui::PushStyleColor(ImGuiCol_FrameBg, 0x0);
			InputTextBox(m_Params.text, textBoxSize, true);
			ImGui::PopStyleColor();

			// Button spacing.
			ImGuiStyle style = ImGui::GetStyle();
			string saveText("Save");
			string discardText("Discard");
			string cancelText("Cancel");

			float32 buttonWidths =
				ImGui::CalcTextSize(discardText.c_str()).x +
				ImGui::CalcTextSize(cancelText.c_str()).x +
				ImGui::CalcTextSize(saveText.c_str()).x +
				style.FramePadding.x * 6.0f;

			float32 contentWidth = ImGui::GetContentRegionAvail().x;
			float32 buttonSpacing = (contentWidth - buttonWidths) / 4.0f;

			// Buttons.
			ImGui::Separator();
			ImGui::SetCursorPosX(buttonSpacing);
			if (ImGui::Button(saveText.c_str()) || (ImGui::IsKeyPressed(ImGuiKey::ImGuiKey_Enter)))
			{
				m_Params.onContinueSave();
				ImGui::CloseCurrentPopup();

				OpenComm::StateMachine().RemoveState<UnsavedChangesOverlayState>(nullptr);
			}

			ImGui::SameLine(0.0f, buttonSpacing);
			if (ImGui::Button(discardText.c_str()) || ImGui::IsKeyPressed(ImGuiKey::ImGuiKey_Escape))
			{

				m_Params.onContinueDiscard();
				ImGui::CloseCurrentPopup();

				OpenComm::StateMachine().RemoveState<UnsavedChangesOverlayState>(nullptr);
			}
			ImGui::SameLine(0.0f, buttonSpacing);
			if (ImGui::Button(cancelText.c_str()) || ImGui::IsKeyPressed(ImGuiKey::ImGuiKey_Escape))
			{
				m_Params.onCancel();
				ImGui::CloseCurrentPopup();

				OpenComm::StateMachine().RemoveState<UnsavedChangesOverlayState>(nullptr);
			}

			ImGui::EndPopup();
		}


	}

}; // End of namespace app.