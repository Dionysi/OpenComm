#include "ColorPickerOverlayState.h"
#include "OpenComm.h"

namespace app
{

	void ColorPickerOverlayState::OnEnable(void* usrPtr)
	{

	}

	void ColorPickerOverlayState::OnDisable(void* usrPtr)
	{

	}

	ColorPickerOverlayState::ColorPickerOverlayState(ColorPickerOverlayStateParams params)
		: m_Params(params), m_ColorI4(ImGui::ColorConvertU32ToFloat4(params.color))
	{

	}

	bool ColorPickerOverlayState::HandleInput(float64 dt)
	{
		return false;
	}

	void ColorPickerOverlayState::Tick(float64 dt)
	{

	}

	void ColorPickerOverlayState::Draw(float64 dt)
	{

	}

	void ColorPickerOverlayState::Gui(float64 dt)
	{
		using namespace ImGuiEx;

		ImGuiID id = ImGui::GetID(m_Params.title.c_str());

		if (!m_PopupOpen)
		{
			m_PopupOpen = true;
			ImGui::OpenPopup(id);
		}

		// Construct the pop-up window.
		if (ImGui::BeginPopupModal(m_Params.title.c_str(), nullptr,
			ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize))
		{

			// Color picker flags.
			ImGuiColorEditFlags pickerFlags =
				ImGuiColorEditFlags_AlphaBar |
				ImGuiColorEditFlags_AlphaPreviewHalf |
				ImGuiColorEditFlags_DisplayRGB |
				ImGuiColorEditFlags_InputRGB |
				ImGuiColorEditFlags_PickerHueWheel;

			if (ImGui::ColorPicker4("##picker", &m_ColorI4.x, pickerFlags))
			{

			}

			// Button spacing.
			ImGuiStyle style = ImGui::GetStyle();
			string continueText("Continue");
			string cancelText("Cancel");

			float32 buttonWidths =
				ImGui::CalcTextSize(cancelText.c_str()).x +
				ImGui::CalcTextSize(continueText.c_str()).x +
				style.FramePadding.x * 4.0f;

			float32 contentWidth = ImGui::GetContentRegionAvail().x;
			float32 buttonSpacing = (contentWidth - buttonWidths) / 3.0f;

			// Buttons.
			ImGui::Separator();
			ImGui::SetCursorPosX(buttonSpacing);
			if (ImGui::Button(continueText.c_str()) || (ImGui::IsKeyPressed(ImGuiKey::ImGuiKey_Enter)))
			{
				if (m_Params.onContinue)
				{
					m_Params.onContinue(ImGui::ColorConvertFloat4ToU32(m_ColorI4));
				}
				ImGui::CloseCurrentPopup();

				OpenComm::StateMachine().RemoveState<ColorPickerOverlayState>();
			}

			ImGui::SameLine(0.0f, buttonSpacing);
			if (ImGui::Button(cancelText.c_str()) || ImGui::IsKeyPressed(ImGuiKey::ImGuiKey_Escape))
			{
				if (m_Params.onCancel)
				{
					m_Params.onCancel();
				}
				ImGui::CloseCurrentPopup();

				OpenComm::StateMachine().RemoveState<ColorPickerOverlayState>();
			}

			ImGui::EndPopup();
		}
	}

}; // End of namespace app.