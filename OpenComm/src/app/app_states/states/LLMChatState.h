#pragma once
#include "types.h"
#include "AppState.h"
#include "app/AI/LLM/LLMClient.h"
#include "app/gui/chatbox/Chatbox.h"

#include "app/project/OCMProject.h"

#include <mutex>

#include <nlohmann/json.hpp>

namespace app
{
	struct LLMChatData
	{
		/*
		* Date that the chat was created.
		*/
		string dateCreated;
		/*
		* Date that the chat was last modified.
		*/
		string lastModified;

		/*
		* Messages corresponding to the chat.
		*/
		std::vector<ImGuiEx::ChatMessage> messages;
		
		NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(LLMChatData, dateCreated, lastModified, messages)
	};

	class LLMChatState : public AppState
	{
	private:

		/*
		* Reference to the active project. Used for data analysis.
		*/
		OCMProject* m_Project = nullptr;

		/*
		* Inference object.
		*/
		std::unique_ptr<LLMClient> m_Client;

		/*
		* Add states corresponding menu items to the menu bar.
		*/
		void AddMenuItems();

		/*
		* Stores the chat-messages between the user and the LLM.
		*/
		LLMChatData m_ChatData;
		/*
		* Current user-message.
		*/
		string m_CurrentMessage;

		/*
		* Stores the detokenized response characters for "smooth" pasting characters.
		*/
		string m_ResponseBuffer;
		/*
		* Counter indicating how long ago the last characters were updated in the chat response.
		*/
		float32 m_ResponseUpdateCounter = 0.0f;

		/*
		* Indicates if LLaMa is currently initialized.
		*/
		bool m_Initialized = false;;
		/*
		* Indicates if the chatbox should be displayed.
		*/
		bool m_DisplayChatboxWindow = false;
		/*
		* Indicates if an inference is currently running. Used for menu items.
		*/
		bool m_InferenceActive = false;
		/*
		* Indicates if the menu items for adjusting the chat state are active.
		*/
		bool m_ChatMenuItemsActive = false;

		/*
		* Used for updating the chat responses.
		*/
		std::mutex m_ChatUpdateMutex;

		/*
		* Path to where the chat is stored.
		*/
		string m_ChatDataPath;

		/*
		* Callback function for when part of the prompt has been processed.
		* @param[in] sub				Substring that became available.
		* @param[in] state				Calling object.
		* @param[in] completed			Indicates if the inference has completed.
		*/
		static void PromptCallback(string sub, void* state, bool completed);

		/*
		* Start a new chat.
		*/
		void NewChat();
		/*
		* Export the current chat to CSV file.
		*/
		void ExportChat();
		/*
		* Import a previous chat from disk.
		* @returns				True on success.
		*/
		bool LoadChat();
		/*
		* Save the current chat to disk.
		*/
		void SaveChatToDisk();

		/*
		* Import labels into the project from a chat message.
		* @param[in] jsonText				Text in json format containing the labels.
		*/
		void ImportLabelsFromChat(string jsonText);
		/*
		* Assign labels to annotations from the chat.
		*/
		void AssignLabelsFromChat(string jsonText);

	protected:

		/*
		* Is called when the app switches to the app state.
		* @param[in, optional] usrPtr			State-specific data.
		*/
		virtual void OnEnable(void* usrPtr = nullptr) override;
		/*
		* Is called when the app switches to a different app-state.
		* @param[in, optional] usrPtr			State-specific data.
		*/
		virtual void OnDisable(void* usrPtr = nullptr) override;


	public:

		/*
		* Initializes the state in a background thread in a non-blocking manner.
		* Whenever LLaMa is initialized correctly, all functionalities of the 
		* app state become available. If initialization fails, the state removes 
		* itself from the state machine.
		*/
		LLMChatState(OCMProject* project);

		/*
		* Send a prompt to the network.
		* @param[in] prompt				Prompt to send to the network.
		* @returns						False if the prompt is empty;
		*								the client is not yet initialized;
		*								or an inference is currently active.
		*/
		bool SendPrompt(string prompt);

		/*
		* Handles user-input for the state.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		* @returns					True if the state should intercept any user input logic for the lower-level states.
		*/
		virtual bool HandleInput(float64 dt) override;
		/*
		* State application logic. Called once per frame.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		virtual void Tick(float64 dt) override;
		/*
		* State generic drawing logic. Called once per frame.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		virtual void Draw(float64 dt) override;
		/*
		* State graphical user interface drawing logic. Called once per frame.
		* @param[in] dt				Time since previous frame in seconds.
		* @param[in] window			Window that renders the application.
		*/
		virtual void Gui(float64 dt) override;

	};

}; // End of namespace app.