#pragma once
#include "types.h"
#include <vector>
#include <functional>

namespace app
{

	namespace ImGuiEx
	{

		enum ChatMessageOwner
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

		/*
		* Represents a single message in the chatbox.
		*/
		struct ChatMessage
		{
			string text;
			ChatMessageOwner owner;
		};

		
		/*
		* Constructs a chatbox gui where the user can display messages belonging
		* to two actors: self and other. The GUI also includes an input textbox
		* where the user can enter a new chat message.
		* @param[in] title					Window title.
		* @param[in] messages				Messages to be displayed -in order- in 
		*									in the chatbox ui.
		* @param[in, out] msg				Text message to be displayed in the input
											text box for the user interaction.
		* @returns							True whenever the user presses enter, 
		*									committing the chat message.
		*/
		bool CreateChatBox(string title, std::vector<ChatMessage> messages, string& msg, bool inputEnabled = true, bool* open = nullptr);



	}; // End of namespace ImGuiEx.


}; // End of namespace app.