#include "LLMState.h"
#include "OpenComm.h"
#include "core/debug/Log.h"

#include "app/AI/LLM/llama/LLamaClient.h"
#include "app/AI/LLM/gemini/GeminiClient.h"

#include "app/utilities/FileDialogUtils.h"
#include "app/utilities/StringUtils.h"

#include "app/gui/widgets/MultilineTextBox.h"

#include <thread>
#include <cmath>
#include <fstream>


namespace app
{



	LLMState::LLMState(std::unique_ptr<LLMClient> client)
		: m_Client(std::move(client)), m_Initialized(true)
	{
		AddMenuItems();
	}

	void LLMState::AddMenuItems()
	{
		MenuItem chatboxItem{};
		chatboxItem.label = string(ICON_FA_COMMENTS " LLM chat");
		chatboxItem.enabled = &m_Initialized;			// Depends on whether LLaMa has been initialized.
		chatboxItem.selected = &m_DisplayChatboxWindow;
		chatboxItem.onClick = [&]() {};
		chatboxItem.shortcut = {};
		AddMenuItem(m_ViewGroupLabel, chatboxItem);

		MenuItem exportItem{};
		exportItem.label = string(ICON_FA_FILE_EXPORT " Export chat");
		exportItem.enabled = &m_Initialized;			// Depends on whether LLaMa has been initialized.
		exportItem.selected = nullptr;
		exportItem.onClick = [&]() { ExportChat(); };
		exportItem.shortcut = {};
		AddMenuItem(m_AnalysisGroupLabel, exportItem);
	}

	void LLMState::SendPrompt(string prompt)
	{
		// Do nothing if LLaMa is not yet initialized.
		if (!m_Initialized) return;
		// Do nothing if the prompt is empty.
		if (prompt.empty()) return;
		// Prompt already running.
		if (m_Client->InferenceActive()) return;

		// Add new text message to the chat.
		m_Messages.push_back({ prompt, ImGuiEx::ChatActor::Self });

		// Create a message for the LLM.
		m_Messages.push_back({ string(""), ImGuiEx::ChatActor::Other});

		// Process prompt.
		m_Client->Prompt(
			prompt,
			[](string sub, void* data)
			{
				LLMState* state = static_cast<LLMState*>(data);

				state->m_ChatUpdateMutex.lock();
				//state->m_Messages.back().text.append(sub.begin(), sub.end());
				state->m_ResponseBuffer.append(sub.begin(), sub.end());
				state->m_ChatUpdateMutex.unlock();
			},
			this);
	}

	void LLMState::PromptCallback(string sub, void* _state)
	{
		// Cast back to state.
		LLMState* state = static_cast<LLMState*>(_state);

		// Trim newlines and spaces from the end of the string.
		while (sub.size() > 0)
		{
			const char c = sub.back();
			if (c != '\n' && c != '\r' && c != '\t' && c != ' ') break;

			// Remove last character.
			sub.pop_back();
		}

		// Append to the message.
		state->m_Messages.back().text.append(sub, sub.size());
	}

	void LLMState::ExportChat()
	{
		// Can't export chat when LLM is currently working.
		if (m_Client->InferenceActive()) return;

		string path;
		if (!FileDialogUtils::SelectSaveFileDialog(path, string(), "Chat", { "*.json" })) return;

		// Add file extension if it was not already added.
		if (!StringUtils::EndsWith(path, ".json")) path.append(".json");

		// Open file.
		std::ofstream file(path, std::ios::trunc);
		if (!file) return;

		// Write to file.
		file << json(m_Messages).dump(4);
		file.close();
	}

	LLMState::LLMState()
		: m_Initialized(false)
	{
		AddMenuItems();


		// Initialize the background thread for initializing the state.
		std::thread
		(
			[](LLMState* state)
			{
				std::unique_ptr<LLMClient> client;

				switch (OpenComm::Config().llmBackend)
				{
				case LLMBackend::LLaMa:
					client = LLamaClient::Create();
					break;
				case LLMBackend::Gemini:
					client = std::make_unique<GeminiClient>();
					break;
				}

				// Succes: set member and signal any state that LLaMa is
				// now ready to be used.
				if (client)
				{
					OpenComm::StateMachine().AcquireBgSyncMutex();
					state->m_Client = std::move(client);
					state->m_Initialized = true;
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
		// Select back-end based on global project settings.

		std::unique_ptr<LLMClient> client; 

		switch (OpenComm::Config().llmBackend)
		{
		case LLMBackend::LLaMa:
			client = LLamaClient::Create();
			break;
		case LLMBackend::Gemini:
			client = std::make_unique<GeminiClient>();
			break;
		}

		if (!client) return nullptr;
		return std::unique_ptr <LLMState>(new LLMState(std::move(client)));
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
		if (m_ResponseBuffer.size() > 0)
		{
			// Update the response counter.
			m_ResponseUpdateCounter += dt;
			if (m_ResponseUpdateCounter > 0.025f)
			{
				m_ResponseUpdateCounter = std::fmod(m_ResponseUpdateCounter, 0.025f);
				
				// Copy character to buffer. 
				m_ChatUpdateMutex.lock();
				
				uint64 nbCharacters = std::min(2llu, m_ResponseBuffer.size());
				m_Messages.back().text.append(m_ResponseBuffer.begin(), m_ResponseBuffer.begin() + nbCharacters);
				m_ResponseBuffer.erase(0, nbCharacters);

				m_ChatUpdateMutex.unlock();
			}

			// Clear any newlines at the start of the last message.
			ImGuiEx::ChatMessage& msg = m_Messages.back();
			while (msg.text.size() > 0)
			{
				const char c = msg.text[0];

				if (c != '\n' && c != '\r' && c != ' ' && c != '\t') break;

				msg.text = msg.text.erase(0, 1);
			}
		}
	}

	void LLMState::Draw(float64 dt)
	{
	}

	void LLMState::Gui(float64 dt)
	{
		// Draw nothing whenever LLaMa is not yet initialized.
		if (!m_Initialized) return;

		// Create the chat window.
		if (m_DisplayChatboxWindow)
		{
			if (ImGuiEx::CreateChatBox(ICON_FA_COMMENTS " LLaMa.cpp", m_Messages, m_CurrentMessage, m_ResponseBuffer.empty() && !m_Client->InferenceActive(), &m_DisplayChatboxWindow))
			{
				// Send a new prompt to the LLM.
				SendPrompt(m_CurrentMessage);
				m_CurrentMessage.clear();
			}
		}
	}

}; // End of namespace app.