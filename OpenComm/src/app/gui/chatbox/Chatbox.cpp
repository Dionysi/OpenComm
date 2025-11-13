#include "Chatbox.h"
#include <ImGui/imgui.h>
#include "app/gui/widgets/InputTextBox.h"
#include "OpenComm.h"
#include <ImGui/imgui_internal.h>

namespace app
{

	namespace ImGuiEx
	{

		struct ChatBoxParams
		{
			ImGuiID activeWidgetID = 0;
			/*
			* Previous maximum scroll y value.
			*/
			float32 pScrollMax = 0.0f;
			/*
			* Previous current scroll value.
			*/
			float32 pScrollCur = 0.0f;

			/*
			* Display the context menu.
			*/
			bool displayContextMenu = false;

			void Reset()
			{
				pScrollMax = ImGui::GetScrollMaxY();
				pScrollCur = ImGui::GetScrollY();
				displayContextMenu = false;
			}

		} params;

		bool CreateChatBox(string title, std::vector<ChatMessage> messages, string& msg, std::vector<ChatBoxAppendItem> appendContextItems, std::vector<ChatBoxContextItem> rightClickContextItems, bool inputEnabled, bool* open)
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

			ImGuiID chatWindowID = ImGui::GetID("##chatbox_messages");
			if (ImGui::BeginChild(chatWindowID, ImVec2(avail.x, messagesHeight)))
			{
				int32 index = 1;
				ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 12.0f);


				// Check if window just dissappeared.
				if (!ImGui::IsWindowFocused() && params.activeWidgetID == chatWindowID)
				{
					params.activeWidgetID = 0;
					params.Reset();
				}

				// Check if window is appearing.
				if ((ImGui::IsWindowFocused() || ImGui::IsWindowAppearing()) && params.activeWidgetID == 0)
				{
					params.activeWidgetID = chatWindowID;
					params.Reset();
				}

				for (ChatMessage& message : messages)
				{
					ImGui::PushID(index++);

					if (message.actor == ChatActor::Self)
					{
						ImGui::Dummy(ImVec2(indent, 0.0f));
						ImGui::SameLine();
					}
					InputTextBox(message.text, ImVec2(msgWidth, 0.0f), true, false);

					// Check if someone clicked on the InputTextBox.
					if (rightClickContextItems.size() > 0 && message.actor == ChatActor::Other)
					{
						if (ImGui::BeginPopupContextItem("##_chatbox_message_popup"))
						{
							for (const ChatBoxContextItem& item : rightClickContextItems)
							{
								if (ImGui::MenuItem(item.name.c_str()))
								{
									item.callback(message.text);
								}
							}
							ImGui::EndPopup();
						}
					}

					ImGui::PopID();

					ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y * 2.0f));
				}
				ImGui::PopStyleVar();


				// Check if the scroll bar is currently active:
				ImGuiID scrollID = ImGui::GetWindowScrollbarID(ImGui::GetCurrentWindow(), ImGuiAxis_Y);
				bool scrollActive = (ImGui::GetActiveID() == scrollID) && (scrollID != 0);

				// Auto scroll window to end. 
				float32 scrollCur = ImGui::GetScrollY();
				float32 scrollMax = ImGui::GetScrollMaxY();

				if (!scrollActive)
				{
					if ((params.pScrollMax - params.pScrollCur) <= (ImGui::GetTextLineHeight() + (style.FramePadding.y + style.ItemSpacing.y) * 2.0f) &&
						params.pScrollMax < scrollMax)
					{
						ImGui::SetScrollY(scrollMax);
					}
				}

				params.pScrollCur = scrollCur;
				params.pScrollMax = scrollMax;


			}
			ImGui::EndChild(); // End of chat messages window.


			float32 inputWidth = avail.x * 0.9f;
			float32 buttonWidth = (avail.x - inputWidth) * 0.5f;

			// Display Input textbox at the bottom of the widget.
			// Set style variables.
			ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 16.0f);
			ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 16.0f);
			ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::GetColorU32(ImGuiCol_FrameBg));

			// Create input text box.
			ImGui::BeginDisabled(!inputEnabled);

			InputTextBox(msg, ImVec2(inputWidth, inputHeight), !inputEnabled, true);
			ImGui::SameLine(0.0f, style.ItemSpacing.x);


			ImGui::BeginDisabled(appendContextItems.size() == 0);
			// Create context button.
			if (ImGui::Button(ICON_FA_PLUS, ImVec2(buttonWidth - style.ItemSpacing.x, inputHeight)))
			{
				params.displayContextMenu = true;
				ImGui::OpenPopup("##llm_chat_append_options");
			}

			ImVec2 btnMin = ImGui::GetItemRectMin();
			ImVec2 btnMax = ImGui::GetItemRectMax();
			ImVec2 btnSize = ImVec2(btnMax.x - btnMin.x, btnMax.y - btnMin.y);

			// Display the context menu.
			if (params.displayContextMenu)
			{
				// Position the popup so its bottom-left sits at the button's top-left
				ImGui::SetNextWindowPos(btnMin, ImGuiCond_Always, ImVec2(0.5f, 1.0f));
				ImGui::SetNextWindowSize(ImVec2(0.0f, 0.0f), ImGuiCond_Always); // same width, auto height

				if (ImGui::BeginPopup("##llm_chat_append_options", ImGuiWindowFlags_NoMove |
					ImGuiWindowFlags_NoTitleBar |
					ImGuiWindowFlags_NoSavedSettings))
				{

					// Draw each of the context items.
					for (ChatBoxAppendItem& item : appendContextItems)
					{
						if (ImGui::MenuItem(item.name.c_str()))
						{
							item.callback();
							ImGui::CloseCurrentPopup();
							params.displayContextMenu = false;
						}
					}

					ImGui::EndPopup();
				}
				else params.displayContextMenu = false;
			}
			ImGui::EndDisabled(); // End disabled for when there are no context items.

			ImGui::SameLine(0.0f, style.ItemSpacing.x);

			// Create confirmation button.
			ImGui::BeginDisabled(msg.empty()); // Disable button whenever text message is empty.
			interaction |= ImGui::Button(ICON_FA_PAPER_PLANE, ImVec2(buttonWidth - style.ItemSpacing.x, inputHeight));
			ImGui::EndDisabled(); // End disabled for button empty text.

			ImGui::EndDisabled(); // End disabled for input not enabled.

			// Pop style variables.
			ImGui::PopStyleColor();
			ImGui::PopStyleVar(2);

			// Check for user pressed enter.
			interaction |= (ImGui::IsKeyPressed(ImGuiKey_Enter, false) && inputEnabled && !msg.empty()
				&& !ImGui::IsKeyDown(ImGuiKey_ModShift) && !ImGui::IsKeyDown(ImGuiKey_ModCtrl));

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