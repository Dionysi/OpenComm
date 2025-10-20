#include "TextInputOverlayState.h"
#include "OpenComm.h"

namespace app
{



	TextInputOverlayState::TextInputOverlayState(TextInputOverlayStateParams params)
		: m_Params(params)
	{
		m_Buffer.clear();
		m_Buffer = m_Params.text;
		m_Buffer.resize(m_Params.maxInputLength + 1);
	}

	void TextInputOverlayState::OnEnable(void* usrPtr)
	{

	}

	void TextInputOverlayState::OnDisable(void* usrPtr)
	{

	}

	bool TextInputOverlayState::HandleInput(float64 dt)
	{
		return false;
	}

	void TextInputOverlayState::Tick(float64 dt)
	{

	}

	void TextInputOverlayState::Draw(float64 dt)
	{

	}

	void TextInputOverlayState::Gui(float64 dt)
	{

		using namespace ImGuiEx;

		ImGuiID id = ImGui::GetID(m_Params.title.c_str());

		if (!m_PopupOpen)
		{
			m_PopupOpen = true;
			ImGui::OpenPopup(id);
		}

		core::Window& window = OpenComm::Window();

		// Construct the pop-up window.
		if (ImGui::BeginPopupModal(m_Params.title.c_str(), nullptr,
			ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize))
		{

			// Focus on text field automatically.
			if (ImGui::IsWindowAppearing())
			{
				ImGui::SetKeyboardFocusHere();
			}

			// Create input text field.
			ImGui::Text(m_Params.inputTextLabel.c_str());
			ImGui::SameLine();

			ImGui::InputText("##popup_input_text", (char*)m_Buffer.c_str(), m_Buffer.capacity());


			// Check if input string is empty for enabling/disabling continue button.
			bool stringEmpty = m_Buffer[0] == '\0';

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
			ImGui::BeginDisabled(stringEmpty);
			if (ImGui::Button(okText.c_str()) || (ImGui::IsKeyPressed(ImGuiKey::ImGuiKey_Enter) && !stringEmpty))
			{
				// Resize string and pass to callback function.
				uint64 len = std::strlen(m_Buffer.c_str());
				string name(len, '\0');
				std::copy(m_Buffer.data(), m_Buffer.data() + len, name.begin());
				m_Params.onContinue(name);

				// Close current popup.
				ImGui::CloseCurrentPopup();

				OpenComm::StateMachine().RemoveState<TextInputOverlayState>(nullptr);


			}
			ImGui::EndDisabled();

			ImGui::SameLine(0.0f, buttonSpacing);
			if (ImGui::Button(cancelText.c_str()) || ImGui::IsKeyPressed(ImGuiKey::ImGuiKey_Escape))
			{
				m_Params.onCancel();
				ImGui::CloseCurrentPopup();
				OpenComm::StateMachine().RemoveState<TextInputOverlayState>(nullptr);
			}

			ImGui::EndPopup();
		}

	}

}; // End of namespace app.