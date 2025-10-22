#include "Chatbox.h"
#include <ImGui/imgui.h>
#include "app/gui/widgets/InputTextBox.h"
#include "OpenComm.h"

namespace app
{

	namespace ImGuiEx
	{

		bool CreateChatBox(string title, std::vector<ChatMessage> messages, string& msg, bool inputEnabled, bool* open)
		{
			bool interaction = false;

			if (!ImGui::Begin(title.c_str(), open))
			{
				ImGui::End();
				return interaction;
			}

			ImVec2 avail = ImGui::GetContentRegionAvail();
			float32 msgWidth = avail.x * 0.80f;
			float32 indent = avail.x * 0.20f;

			ImGuiStyle& style = ImGui::GetStyle();

			// Display each of the messages in the chatbox. 
			// Display them in their own child window such 
			// that they get their own scroll bar.
			float32 inputHeight = 4.0f * (ImGui::GetTextLineHeight() + style.FramePadding.y);
			float32 messagesHeight = avail.y - inputHeight - 3.0f * style.ItemSpacing.y;

			if (ImGui::BeginChild("##chatbox_messages", ImVec2(avail.x, messagesHeight)))
			{
				int32 index = 1;
				ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 12.0f);

				for (ChatMessage& message : messages)
				{
					ImGui::PushID(index++);

					(message.owner == ChatMessageOwner::Self) ?
						ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::GetColorU32(ImGuiCol_FrameBg, 0.6f)) :
						ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::GetColorU32(ImGuiCol_TextDisabled, 0.6f));



					if (message.owner == ChatMessageOwner::Self)
					{
						ImGui::Dummy(ImVec2(indent, 0.0f));
						ImGui::SameLine();
					}
					InputTextBox(message.text, ImVec2(msgWidth, 0.0f), true);

					ImGui::PopStyleColor();
					ImGui::PopID();

					ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y * 2.0f));
				}
				ImGui::PopStyleVar();

			}
			ImGui::EndChild();


			float32 inputWidth = avail.x * 0.9f;

			// Display Input textbox at the bottom of the widget.
			// Set style variables.
			ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 16.0f);
			ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 16.0f);
			ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::GetColorU32(ImGuiCol_FrameBg));

			// Create input text box.
			ImGui::BeginDisabled(!inputEnabled);
			InputTextBox(msg, ImVec2(inputWidth, inputHeight), !inputEnabled, true);
			ImGui::SameLine(0.0f, style.ItemSpacing.x);

			// Create confirmation button.
			ImGui::BeginDisabled(msg.empty()); // Disable button whenever text message is empty.
			interaction |= ImGui::Button(ICON_FA_PAPER_PLANE, ImVec2(avail.x - inputWidth - style.ItemSpacing.x, inputHeight));
			ImGui::EndDisabled(); // End disabled for button empty text.
			
			ImGui::EndDisabled(); // End disabled for input not enabled.

			// Pop style variables.
			ImGui::PopStyleColor();
			ImGui::PopStyleVar(2);

			// Check for user pressed enter.
			interaction |= (ImGui::IsKeyPressed(ImGuiKey_Enter, false) && inputEnabled && !msg.empty());

			// Remove focus from chatbox.
			if (interaction)
			{
				ImGui::SetWindowFocus(0);
			}

			ImGui::End();
			return interaction;
		}
	}; // End of namespace ImGuiEx.


}; // End of namespace app.