#pragma once
#include "types.h"
#include "app/AI/LLM/LLMClient.h"
#include <deque>

#include <nlohmann/json.hpp>
using nlohmann::json;

namespace app
{

	class GeminiClient : public LLMClient
	{

	private:
		/*
		* Represents a turn, either user or client.
		*/
		struct Turn
		{
			string role;
			string text;
		};

		/*
		* Stores each previous turn.
		*/
		std::deque<Turn> m_TurnHistory;

		/*
		* Build a request from the turn history and the current user prompt.
		*/
		json BuildRequest(const string& prompt);
		/*
		* Builds a json object from a turn.
		*/
		json TurnToContent(const Turn& turn);

		/*
		* Commit a turn to the turn history and update history to not exceed turn limit.
		* @param[in] prompt					User prompt that started the turn.
		* @param[in] reply					Model reply to user turn.
		*/
		void CommitTurn(const string& prompt, const string& reply);

	public:

		/*
		* Check if an inference is currently active.
		*/
		bool InferenceActive() override;
		/*
		* Send a prompt to the LLM for inference.
		* @param[in] prompt					User prompt.
		* @param[in] callback				Callback function that is called whenever part of the result is returned.
		* @param[in] data					User defined data passed to the callback function. Typically the calling object.
		*/
		bool Prompt(string prompt, std::function<void(string, void*, bool)> callback, void* data) override;
		/*
		* Clear the chat history.
		*/
		void ClearChat() override;
		/*
		* Clears the chat and then reconfigures the chat state from the messages.
		* @param[in] messages				New chat messages used to initialize the chat state from.
		*									The messages list is expected to alternate between user and
		*									LLM messages, where it starts with a user message.
		*/
		void ResetChatState(std::vector<string> messages) override;
	};


}; // End of namespace app.