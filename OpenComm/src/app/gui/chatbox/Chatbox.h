#pragma once
#include "types.h"
#include <vector>
#include <functional>

#include <nlohmann/json.hpp>
using nlohmann::json;

namespace app
{

	namespace ImGuiEx
	{

		enum ChatActor
		{
			/*
			* Chat message is owned by self.
			*/
			Self,
			/*
			* Chat message is owned by other.
			*/
			Other
		};

		NLOHMANN_JSON_SERIALIZE_ENUM(ChatActor,
			{
				{ChatActor::Self, "Self"},
				{ChatActor::Other,  "Other"}
			});

		inline string ChatActorToString(ChatActor actor)
		{
			return json(actor).get<string>();
		};

		inline ChatActor StringToChatActor(const string& s)
		{
			return json(s).get<ChatActor>();
		}

		/*
		* Represents a single message in the chatbox.
		*/
		struct ChatMessage
		{
			string text;
			ChatActor actor;

			NLOHMANN_DEFINE_TYPE_INTRUSIVE_WITH_DEFAULT(ChatMessage, text, actor)
		};


		/*
		* Context item for the "+" button.
		*/
		struct ChatBoxAppendItem
		{
			string name;
			std::function<void()> callback;
		};

		/*
		* Context item for right-clicking a response.
		*/
		struct ChatBoxContextItem
		{
			string name;
			/*
			* Callback function for when the user clicks on the context item. 
			* @param[in]				Message text of the clicked item.
			*/
			std::function<void(string)> callback;
		};
		
		/*
		* Constructs a chatbox gui where the user can display messages belonging
		* to two actors: self and other. The GUI also includes an input textbox
		* where the user can enter a new chat message.
		* @param[in] title						Window title.
		* @param[in] messages					Messages to be displayed -in order- in 
		*										in the chatbox ui.
		* @param[in] appendContextItems			Items displayed in the context menu of the
		*										"+" button.
		* @param[in, out] msg					Text message to be displayed in the input
												text box for the user interaction.
		* @returns								True whenever the user presses enter, 
		*										committing the chat message.
		*/
		bool CreateChatBox(
			string title, std::vector<ChatMessage> messages, 
			string& msg, std::vector<ChatBoxAppendItem> appendContextItems, std::vector<ChatBoxContextItem> rightClickContextItems, 
			bool inputEnabled = true, bool* open = nullptr
		);



	}; // End of namespace ImGuiEx.


}; // End of namespace app.