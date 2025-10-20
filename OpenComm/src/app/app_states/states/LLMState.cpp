#include "LLMState.h"
#include "app/AI/LLM/LLama.h"
#include "core/debug/Log.h"
#include "app/gui/widgets/MultilineTextBox.h"

namespace app
{



	LLMState::LLMState(std::unique_ptr<LLama> llama)
		: m_LLama(std::move(llama))
	{
		MenuItem chatboxItem{};
		chatboxItem.label = string(ICON_FA_MICROCHIP " LLM chat");
		chatboxItem.enabled = &s_MenuItemEnabled;
		chatboxItem.selected = &m_DisplayChatboxWindow;
		chatboxItem.onClick = [&]() {};
		chatboxItem.shortcut = {};
		AddMenuItem(m_ViewGroupLabel, chatboxItem);
	}

	void LLMState::SendPrompt()
	{

	}

	std::unique_ptr<LLMState> LLMState::Create()
	{
		std::unique_ptr<LLama> llama = LLama::Create();

		if (!llama) return nullptr;
		return std::unique_ptr <LLMState>(new LLMState(std::move(llama)));
	}

	void LLMState::OnEnable(void* usrPtr)
	{
	}

	void LLMState::OnDisable(void* usrPtr)
	{
	}

	bool LLMState::HandleInput(float64 dt)
	{
		return false;
	}

	void LLMState::Tick(float64 dt)
	{
	}

	void LLMState::Draw(float64 dt)
	{
	}

	void LLMState::Gui(float64 dt)
	{
		// Create the chat window.
		if (m_DisplayChatboxWindow)
		{
			if (ImGuiEx::CreateChatBox(ICON_FA_MICROCHIP " LLaMa.cpp", m_Messages, m_CurrentMessage, false, &m_DisplayChatboxWindow))
			{
				// Send a new prompt to the LLM.
				SendPrompt();
			}
		}
	}

}; // End of namespace app.