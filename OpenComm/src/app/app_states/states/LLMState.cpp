#include "LLMState.h"
#include "OpenComm.h"
#include "app/AI/LLM/LLama.h"
#include "core/debug/Log.h"
#include "app/gui/widgets/MultilineTextBox.h"
#include <thread>


namespace app
{



	LLMState::LLMState(std::unique_ptr<LLama> llama)
		: m_LLama(std::move(llama)), m_LLamaInitialized(true)
	{
		AddMenuItems();
	}

	void LLMState::AddMenuItems()
	{
		MenuItem chatboxItem{};
		chatboxItem.label = string(ICON_FA_MICROCHIP " LLM chat");
		chatboxItem.enabled = &m_LLamaInitialized;			// Depends on whether LLaMa has been initialized.
		chatboxItem.selected = &m_DisplayChatboxWindow;
		chatboxItem.onClick = [&]() {};
		chatboxItem.shortcut = {};
		AddMenuItem(m_ViewGroupLabel, chatboxItem);
	}

	void LLMState::SendPrompt(string prompt)
	{
		// Do nothing if LLaMa is not yet initialized.
		if (!m_LLamaInitialized) return;
		// Do nothing if the prompt is empty.
		if (prompt.empty()) return;

	}

	LLMState::LLMState()
		: m_LLamaInitialized(false)
	{
		AddMenuItems();


		// Initialize the background thread for initializing the state.
		std::thread
		(
			[](LLMState* state)
			{
				std::unique_ptr<LLama> ptr = LLama::Create();

				// Succes: set member and signal any state that LLaMa is
				// now ready to be used.
				if (ptr)
				{
					OpenComm::StateMachine().AcquireBgSyncMutex();
					state->m_LLama = std::move(ptr);
					state->m_LLamaInitialized = true;
					OpenComm::StateMachine().ReleaseBgSyncMutex();
				}
				// Faillure: remove the state from the state machine.
				else
				{
					OpenComm::StateMachine().AcquireBgSyncMutex();
					OpenComm::StateMachine().RemoveState<LLMState>();
					OpenComm::StateMachine().ReleaseBgSyncMutex();
				}

			}, this
		).detach();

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
		// Draw nothing whenever LLaMa is not yet initialized.
		if (!m_LLamaInitialized) return;

		// Create the chat window.
		if (m_DisplayChatboxWindow)
		{
			if (ImGuiEx::CreateChatBox(ICON_FA_MICROCHIP " LLaMa.cpp", m_Messages, m_CurrentMessage, true, &m_DisplayChatboxWindow))
			{
				// Send a new prompt to the LLM.
				SendPrompt(m_CurrentMessage);
				m_CurrentMessage.clear();
			}
		}
	}

}; // End of namespace app.