#include "LongTextInputOverlay.h"
#include "OpenComm.h"
#include "app/gui/widgets/InputTextBox.h"

namespace app
{



	LongTextInputOverlayState::LongTextInputOverlayState(LongTextInputOverlayStateParams params)
		: m_Params(params)
	{
		m_Buffer = m_Params.text;
	}

	void LongTextInputOverlayState::OnEnable(void* usrPtr)
	{

	}

	void LongTextInputOverlayState::OnDisable(void* usrPtr)
	{

	}

	bool LongTextInputOverlayState::HandleInput(float64 dt)
	{
		return false;
	}

	void LongTextInputOverlayState::Tick(float64 dt)
	{

	}

	void LongTextInputOverlayState::Draw(float64 dt)
	{

	}

	void LongTextInputOverlayState::Gui(float64 dt)
	{

		using namespace ImGuiEx;

		ImGuiID id = ImGui::GetID(m_Params.title.c_str());

		if (!m_PopupOpen)
		{
			m_PopupOpen = true;
			ImGui::OpenPopup(id);
		}

		// Construct the pop-up window.
		//ImGui::SetNextWindowSizeConstraints(ImVec2(480, 360), ImVec2(FLT_MAX, FLT_MAX));
		if (ImGui::BeginPopupModal(m_Params.title.c_str(), nullptr ))
		{
			ImVec2 avail = ImGui::GetContentRegionAvail();
			ImGuiStyle& style = ImGui::GetStyle();

			// Focus on text field automatically.
			if (ImGui::IsWindowAppearing())
			{
				ImGui::SetKeyboardFocusHere();
			}

			// Create input text field.
			ImGui::TextWrapped(m_Params.inputTextLabel.c_str());
			ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y));
			ImGuiEx::InputTextBox(m_Buffer, ImVec2(avail.x, 0), false, true, ImGuiCol_WindowBg);

			ImGui::GetWindowDrawList()->AddRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), 0xFFFFFFFF, style.FrameRounding);


			// Check if input string is empty for enabling/disabling continue button.
			bool stringEmpty = m_Buffer[0] == '\0';

			// Button spacing.
			string okText("Continue");
			string cancelText("Cancel");
			float32 buttonWidths = ImGui::CalcTextSize(okText.c_str()).x + ImGui::CalcTextSize(cancelText.c_str()).x +
				style.FramePadding.x * 4.0f;

			float32 contentWidth = ImGui::GetContentRegionAvail().x;
			float32 buttonSpacing = (contentWidth - buttonWidths) / 3.0f;

			// Buttons.
			ImGui::Separator();
			ImGui::SetCursorPosX(buttonSpacing);
			ImGui::BeginDisabled(stringEmpty);
			if (ImGui::Button(okText.c_str()))
			{
				// Resize string and pass to callback function.
				uint64 len = std::strlen(m_Buffer.c_str());
				string name(len, '\0');
				std::copy(m_Buffer.data(), m_Buffer.data() + len, name.begin());
				m_Params.onContinue(name);

				// Close current popup.
				ImGui::CloseCurrentPopup();

				OpenComm::StateMachine().RemoveState<LongTextInputOverlayState>(nullptr);
			}

			ImGui::EndDisabled();

			ImGui::SameLine(0.0f, buttonSpacing);
			if (ImGui::Button(cancelText.c_str()) || ImGui::IsKeyPressed(ImGuiKey::ImGuiKey_Escape))
			{
				if (m_Params.onCancel) m_Params.onCancel();
				ImGui::CloseCurrentPopup();
				OpenComm::StateMachine().RemoveState<LongTextInputOverlayState>(nullptr);
			}

			ImGui::EndPopup();
		}

	}

}; // End of namespace app.