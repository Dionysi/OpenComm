#include "LLMChatState.h"
#include "OpenComm.h"
#include "core/debug/Log.h"

#include "app/AI/LLM/llama/LLamaClient.h"
#include "app/AI/LLM/gemini/GeminiClient.h"

#include "app/utilities/FileDialogUtils.h"
#include "app/utilities/StringUtils.h"
#include "app/utilities/PTSFormatUtils.h"

#include "app/gui/widgets/MultilineTextBox.h"

#include "overlays/LongTextInputOverlay.h"

#include <thread>
#include <cmath>
#include <fstream>

#include <nlohmann/json.hpp>
using nlohmann::json;

namespace app
{


	void LLMChatState::AddMenuItems()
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

		MenuItem clearChatItem{};
		clearChatItem.label = string(ICON_FA_COMMENT_SLASH " Clear chat");
		clearChatItem.enabled = &m_InferenceActive;
		clearChatItem.selected = nullptr;
		clearChatItem.onClick = [&]()
			{
				if (m_Client->InferenceActive()) return;
				m_Client->ClearChat();
				m_Messages.clear();
				m_ResponseBuffer.clear();
			};
		clearChatItem.shortcut = {};
		AddMenuItem(m_AnalysisGroupLabel, clearChatItem);
	}

	void LLMChatState::PromptCallback(string sub, void* _state)
	{
		// Cast back to state.
		LLMChatState* state = static_cast<LLMChatState*>(_state);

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


	void LLMChatState::ExportChat()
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


	void LLMChatState::ImportLabelsFromChat(string jsonText)
	{
		// Try to convert to json.
		json j = json::parse(jsonText, 0, false);
		if (j.is_discarded())
		{
			core::Debug::Log("[LLMChatState::ImportLabelsFromChat] Invalid JSON");
			core::Debug::Log(jsonText.c_str());
			return;
		}

		// Parse json.
		if (!j.is_array())
		{
			core::Debug::Log("[LLMChatState::ImportLabelsFromChat] Invalid JSON");
			core::Debug::Log(jsonText.c_str());
			return;
		}
		
		std::vector<json> labels = j.get<std::vector<json>>();
		if (labels.size() == 0) return;

		m_Project->StartCommandChain();

		for (json& label : labels)
		{
			// Could not find the label value.
			if (!label.contains("label")) continue;
			// Add label to the project.
			string labelString = label["label"].get<string>();

			m_Project->AddLabel(labelString);
		}

		m_Project->EndCommandChain();
	}

	void LLMChatState::AssignLabelsFromChat(string jsonText)
	{
		// Try to convert to json.
		json j = json::parse(jsonText, 0, false);
		if (j.is_discarded())
		{
			core::Debug::Log("[LLMChatState::ImportLabelsFromChat] Invalid JSON");
			core::Debug::Log(jsonText.c_str());
			return;
		}

		// Parse json.
		if (!j.is_array())
		{
			core::Debug::Log("[LLMChatState::ImportLabelsFromChat] Invalid JSON");
			core::Debug::Log(jsonText.c_str());
			return;
		}

		// Parse entries.
		std::vector<json> entries = j.get<std::vector<json>>();

		if (entries.size() == 0) return;

		m_Project->StartCommandChain();

		for (json& entry : entries)
		{
			// Search for required properties.
			if (!entry.contains("label")) continue;
			if (!entry.contains("segment_id")) continue;
			if (!entry.contains("speaker_id")) continue;

			// Retrieve data from entry.
			string label = entry["label"].get<string>();
			uint32 annotationID = entry["segment_id"].get<int32>();
			uint32 actorID = entry["speaker_id"].get<int32>();

			// Set the label.
			m_Project->SetAnnotationLabel(ObjectIdentifier{ annotationID, actorID }, label);
		}

		m_Project->EndCommandChain();
	}


	LLMChatState::LLMChatState(OCMProject* project)
		: m_Initialized(false), m_Project(project)
	{
		AddMenuItems();


		// Initialize the background thread for initializing the state.
		std::thread
		(
			[](LLMChatState* state)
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
					OpenComm::StateMachine().RemoveState<LLMChatState>();
					OpenComm::StateMachine().ReleaseBgSyncMutex();
				}

			}, this
		).detach();

	}

	bool LLMChatState::SendPrompt(string prompt)
	{
		// Do nothing if LLaMa is not yet initialized.
		if (!m_Initialized) return false;
		// Do nothing if the prompt is empty.
		if (prompt.empty()) return false;
		// Prompt already running.
		if (m_Client->InferenceActive()) return false;

		// Add new text message to the chat.
		m_Messages.push_back({ prompt, ImGuiEx::ChatActor::Self });

		// Create a message for the LLM.
		m_Messages.push_back({ string(""), ImGuiEx::ChatActor::Other });

		// Process prompt.
		m_Client->Prompt(
			prompt,
			[](string sub, void* data)
			{
				LLMChatState* state = static_cast<LLMChatState*>(data);

				state->m_ChatUpdateMutex.lock();
				state->m_ResponseBuffer.append(sub.begin(), sub.end());
				state->m_ChatUpdateMutex.unlock();
			},
			this);

		return true;
	}

	void LLMChatState::OnEnable(void* usrPtr)
	{
	}

	void LLMChatState::OnDisable(void* usrPtr)
	{
	}


	bool LLMChatState::HandleInput(float64 dt)
	{
		return false;
	}

	void LLMChatState::Tick(float64 dt)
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

	void LLMChatState::Draw(float64 dt)
	{
	}

	void LLMChatState::Gui(float64 dt)
	{
		m_InferenceActive = !m_Initialized || m_Client->InferenceActive();

		// Draw nothing whenever LLaMa is not yet initialized.
		if (!m_Initialized) return;

		// Create the chat window.
		if (m_DisplayChatboxWindow)
		{
			std::vector<ImGuiEx::ChatBoxAppendItem> appendItems;

			ImGuiEx::ChatBoxAppendItem appendSelectedItem;
			appendSelectedItem.name = string("Append selected segments");
			appendSelectedItem.callback = [&]()
				{
					// No selection.
					if (m_Project->selectedItems().size() == 0) return;

					m_CurrentMessage.append("\n");

					// Go over the selected items in the project.
					for (const ObjectIdentifier& id : m_Project->SelectedItems())
					{
						const Annotation* selected = m_Project->FindAnnotation(id);
						if (!selected) continue;

						m_CurrentMessage.append(StringUtils::Format("{ GetID: %u, speaker: %u, start: %s, end: %s, text: %s }\n",
							selected->id,
							id.actorID,
							PTSFormatUtils::MillisecondsToString(selected->start).c_str(),
							PTSFormatUtils::MillisecondsToString(selected->end).c_str(),
							selected->description.c_str()
						));
					}
				};
			appendItems.push_back(appendSelectedItem);

			ImGuiEx::ChatBoxAppendItem appendAllItem;
			appendAllItem.name = string("Append all segments");
			appendAllItem.callback = [&]()
				{
					m_CurrentMessage.append("\n");

					for (const OCMActorData& actor : m_Project->Actors())
					{
						for (const Annotation& annotation : actor.annotations)
						{
							m_CurrentMessage.append(StringUtils::Format("{ segment_id: %u, speaker_id: %u, start: %s, end: %s, text: %s }\n",
								annotation.id,
								actor.actorID,
								PTSFormatUtils::MillisecondsToString(annotation.start).c_str(),
								PTSFormatUtils::MillisecondsToString(annotation.end).c_str(),
								annotation.description.c_str()
							));
						}
					}
				};
			appendItems.push_back(appendAllItem);



			std::vector<ImGuiEx::ChatBoxContextItem> contextItems;

			ImGuiEx::ChatBoxContextItem importLabelsItem;
			importLabelsItem.name = string(ICON_FA_FILE_IMPORT " Import labels");
			importLabelsItem.callback = [&](string msg)
				{
					LongTextInputOverlayStateParams params;
					params.title = importLabelsItem.name;
					params.text = msg;
					params.inputTextLabel = string("Modify to import as json.");
					params.onContinue = [&](string text) { ImportLabelsFromChat(text); };
					OpenComm::StateMachine().PushState(std::make_unique<LongTextInputOverlayState>(params));
				};
			contextItems.push_back(importLabelsItem);


			ImGuiEx::ChatBoxContextItem assignLabelsItem;
			assignLabelsItem.name = string(ICON_FA_TAGS " Assign labels");
			assignLabelsItem.callback = [&](string msg)
				{
					LongTextInputOverlayStateParams params;
					params.title = importLabelsItem.name;
					params.text = msg;
					params.inputTextLabel = string("Modify to import as json.");
					params.onContinue = [&](string text) { AssignLabelsFromChat(text); };
					OpenComm::StateMachine().PushState(std::make_unique<LongTextInputOverlayState>(params));
				};
			contextItems.push_back(assignLabelsItem);


			string llmBackendString = LLMBackendToString(OpenComm::Config().llmBackend);
			if (ImGuiEx::CreateChatBox(string(ICON_FA_COMMENTS " ") + llmBackendString, m_Messages, m_CurrentMessage, appendItems, contextItems, m_ResponseBuffer.empty() && !m_Client->InferenceActive(), &m_DisplayChatboxWindow))
			{
				// Send a new prompt to the LLM.
				SendPrompt(m_CurrentMessage);
				m_CurrentMessage.clear();
			}
		}
	}

}; // End of namespace app.