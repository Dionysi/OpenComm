#include "NotificationOverlay.h"
#include <ImGui/imgui.h>
#include "app/gui/widgets/InputTextBox.h" 
#include "OpenComm.h"

namespace app
{
	NotificationOverlayState::NotificationOverlayState(NotificationOverlayStateParams params)
		: m_Params(params)
	{

	}

	void NotificationOverlayState::OnEnable(void* usrPtr)
	{

	}

	void NotificationOverlayState::OnDisable(void* usrPtr)
	{

	}

	bool NotificationOverlayState::HandleInput(float64 dt)
	{
		return true; // Swallow all input.
	}

	void NotificationOverlayState::Tick(float64 dt)
	{

	}

	void NotificationOverlayState::Draw(float64 dt)
	{

	}

	void NotificationOverlayState::Gui(float64 dt)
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
			ImVec2 textBoxSize(192.0f * 2.0f * OpenComm::Window().m_ContentScaleX,
				108.0f * 2.0f * OpenComm::Window().m_ContentScaleY);

			ImGui::PushStyleColor(ImGuiCol_FrameBg, 0x0);
			InputTextBox(m_Params.text, textBoxSize, true);
			ImGui::PopStyleColor();

			// Button spacing.
			ImGuiStyle style = ImGui::GetStyle();
			string continueText("Continue");

			float32 buttonWidths =
				ImGui::CalcTextSize(continueText.c_str()).x +
				style.FramePadding.x * 2.0f;

			float32 contentWidth = ImGui::GetContentRegionAvail().x;
			float32 buttonSpacing = (contentWidth - buttonWidths) / 2.0f;

			// Buttons.
			ImGui::Separator();
			ImGui::SetCursorPosX(buttonSpacing);
			if (ImGui::Button(continueText.c_str()) || (ImGui::IsKeyPressed(ImGuiKey::ImGuiKey_Enter)))
			{
				m_Params.onContinue();
				ImGui::CloseCurrentPopup();

				OpenComm::StateMachine().RemoveState<NotificationOverlayState>(nullptr);
			}

			ImGui::EndPopup();
		}
	}
};