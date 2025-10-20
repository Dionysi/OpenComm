#pragma once
#include "types.h"
#include "AppState.h"
#include "app/AI/LLM/LLama.h"
#include "app/gui/chatbox/Chatbox.h"

namespace app
{


	class LLMState : public AppState
	{
	private:

		std::unique_ptr<LLama> m_LLama;

		LLMState(std::unique_ptr<LLama> llama);

		/*
		* Stores the chat-messages between the user and the LLM.
		*/
		std::vector<ImGuiEx::ChatMessage> m_Messages;
		/*
		* Current user-message.
		*/
		string m_CurrentMessage;

		/*
		* Indicates if the chatbox should be displayed.
		*/
		bool m_DisplayChatboxWindow = true;

		/*
		* Send a prompt to the network.
		*/
		void SendPrompt();

	public:

		/*
		* Tries to create the LLMState by initializing the LLama backend.
		* On proper initialization, returns a unique pointer to the app
		* state. Nullptr when faild to initialize llama.
		*/
		static std::unique_ptr<LLMState> Create();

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