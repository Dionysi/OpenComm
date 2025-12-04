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

#include "app/config/Config.h"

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


		MenuItem newChatItem{};
		newChatItem.label = string(ICON_FA_FILE_CIRCLE_PLUS " New");
		newChatItem.enabled = &m_ChatMenuItemsActive;
		newChatItem.selected = nullptr;
		newChatItem.onClick = [&]() { NewChat(); };
		newChatItem.shortcut = {};
		//AddMenuItem(m_AnalysisGroupLabel, newChatItem);

		MenuItem importChatItem{};
		importChatItem.label = string(ICON_FA_FILE_ARROW_DOWN " Load");
		importChatItem.enabled = &m_ChatMenuItemsActive;
		importChatItem.selected = nullptr;
		importChatItem.onClick = [&]() { LoadChat(); };
		importChatItem.shortcut = {};
		//AddMenuItem(m_AnalysisGroupLabel, importChatItem);

		MenuItem exportChatItem{};
		exportChatItem.label = string(ICON_FA_FILE_EXPORT " Export");
		exportChatItem.enabled = &m_Initialized;			// Depends on whether LLaMa has been initialized.
		exportChatItem.selected = nullptr;
		exportChatItem.onClick = [&]() { ExportChat(); };
		exportChatItem.shortcut = {};
		//AddMenuItem(m_AnalysisGroupLabel, exportChatItem);


		MenuItem chatItem{};
		chatItem.label = string(ICON_FA_MESSAGE " Chat");
		chatItem.enabled = &s_MenuItemEnabled;
		chatItem.selected = nullptr;
		chatItem.onClick = []() {};
		chatItem.shortcut = {};
		chatItem.subMenu = { newChatItem, importChatItem, exportChatItem };
		AddMenuItem(m_AnalysisGroupLabel, chatItem);

	}

	void LLMChatState::PromptCallback(string sub, void* data, bool completed)
	{
		if (completed) return;

		LLMChatState* state = static_cast<LLMChatState*>(data);

		state->m_ChatUpdateMutex.lock();
		state->m_ResponseBuffer.append(sub.begin(), sub.end());
		state->m_ChatUpdateMutex.unlock();
	}


	void LLMChatState::NewChat()
	{
		if (m_Client->InferenceActive()) return;

		// Clear the previous chat.
		m_Client->ClearChat();
		m_ResponseBuffer.clear();

		string now = Config::GetCurrentDateTime();
		m_ChatDataPath = Config::GetDefaultSavePath() + string("\\ocm-chat_") + now + ".json";

		m_ChatData.messages.clear();
		m_ChatData.lastModified = now;
		m_ChatData.dateCreated = now;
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
		json j = m_ChatData;
		file << j.dump(4);
		file.close();
	}

	bool LLMChatState::LoadChat()
	{
		// Select file from disk.
		string path;
		if (!FileDialogUtils::SelectSingleFileDialog(path, "Chat", { "*.json" })) return false;

		// Open json file.
		std::ifstream ifs(path);
		if (!ifs) return false;

		// Parse json.
		json j = json::parse(ifs);

		// Retrieve chat data.
		m_ChatData = j.get<LLMChatData>();

		// Set the file path for the chat.
		m_ChatDataPath = path;

		// Prepare chat data for resetting chat state.
		std::vector<string> messages;
		for (const auto& message : m_ChatData.messages)
		{
			messages.push_back(message.text);
		}

		m_Client->ResetChatState(messages);
	}

	void LLMChatState::SaveChatToDisk()
	{
		if (m_ChatDataPath.empty())
		{
			// Set default file path.
			string now = Config::GetCurrentDateTime();
			m_ChatDataPath = Config::GetDefaultSavePath() + string("\\ocm-chat_") + now + ".json";
		}

		// Update modified member.
		m_ChatData.lastModified = Config::GetCurrentDateTime();

		// Save file to disk.
		json j = m_ChatData;

		std::ofstream ofs(m_ChatDataPath, std::ios::out | std::ios::trunc);
		// Failed to open file. Clear path and return.
		if (!ofs)
		{
			m_ChatDataPath.clear();
			return;
		}

		// Write file then close.
		ofs << j.dump(4);
		ofs.close();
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

					// Initialize a new chat.
					state->NewChat();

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
		m_ChatData.messages.push_back({ prompt, ImGuiEx::ChatActor::Self });

		// Create a message for the LLM.
		m_ChatData.messages.push_back({ string(""), ImGuiEx::ChatActor::Other });

		// Process prompt.
		m_Client->Prompt(
			prompt,
			[](string sub, void* data, bool completed)
			{
				PromptCallback(sub, data, completed);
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
				m_ChatData.messages.back().text.append(m_ResponseBuffer.begin(), m_ResponseBuffer.begin() + nbCharacters);
				m_ResponseBuffer.erase(0, nbCharacters);

				m_ChatUpdateMutex.unlock();
			}

			// Clear any newlines at the start of the last message.
			ImGuiEx::ChatMessage& msg = m_ChatData.messages.back();
			while (msg.text.size() > 0)
			{
				const char c = msg.text[0];

				if (c != '\n' && c != '\r' && c != ' ' && c != '\t') break;

				msg.text = msg.text.erase(0, 1);
			}

			// End of inference and data processing.
			if (m_ResponseBuffer.size() == 0 && !m_Client->InferenceActive())
			{
				// Save chat to disk.
				SaveChatToDisk();
			}
		}
	}

	void LLMChatState::Draw(float64 dt)
	{
	}

	void LLMChatState::Gui(float64 dt)
	{
		m_InferenceActive = (!m_Initialized || m_Client->InferenceActive());
		m_ChatMenuItemsActive = (m_Initialized && !m_Client->InferenceActive() && m_ResponseBuffer.size() == 0);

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
					if (m_Project->GetSelectedItems().size() == 0) return;

					m_CurrentMessage.append("\n");

					// Go over the selected items in the project.
					for (const ObjectIdentifier& id : m_Project->SelectedItems())
					{
						const Annotation* selected = m_Project->FindAnnotation(id);
						if (!selected) continue;

						m_CurrentMessage.append(StringUtils::Format("{ segment_id: %u, speaker_id: %u, start: %s, end: %s, text: %s }\n",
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
					params.title = assignLabelsItem.name;
					params.text = msg;
					params.inputTextLabel = string("Modify to import as json.");
					params.onContinue = [&](string text) { AssignLabelsFromChat(text); };
					OpenComm::StateMachine().PushState(std::make_unique<LongTextInputOverlayState>(params));
				};
			contextItems.push_back(assignLabelsItem);


			string llmBackendString = LLMBackendToString(OpenComm::Config().llmBackend);
			if (ImGuiEx::CreateChatBox(string(ICON_FA_COMMENTS " ") + llmBackendString, m_ChatData.messages, m_CurrentMessage, appendItems, contextItems, m_ResponseBuffer.empty() && !m_Client->InferenceActive(), &m_DisplayChatboxWindow))
			{
				// Send a new prompt to the LLM.
				SendPrompt(m_CurrentMessage);
				m_CurrentMessage.clear();
			}
		}
	}

}; // End of namespace app.