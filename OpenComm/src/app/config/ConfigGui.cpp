#include "ConfigGui.h"
#include "OpenComm.h"
#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>

#include "app/gui/GuiStyle.h"
#include "app/gui/GuiHeader.h"
#include "app/gui/widgets/Dropdown.h"
#include "app/gui/widgets/InputTextBox.h"

#include "app/utilities/FileDialogUtils.h"

namespace app
{

	namespace ImGuiEx
	{
		struct CreateConfigGuiParams
		{
			// Selected properties to display.
			int32 propertiesIndex = 0;

			// Indicates if the user was changing the gui appearance in the previous frame.
			bool isChangingAppearance = false;

			// Selection for LLaMa inference backend.
			int32 llamaBackendIndex = 0;
			std::vector<string> availableLLamaBackends;

			// Selection for LLM backend.
			int32 llmBackendIndex = 0;
			std::vector<string> availableLLMBackends;

			// Selection for audio output device.
			int32 audioDeviceIndex = 0;
			std::vector<string> availableAudioDevices;

		} configGuiParams;

		/*
		* Sets up the table for displaying the gui items.
		*/
		void SetupTable(float32 labelWidth)
		{
			ImGui::TableSetupColumn("labels", ImGuiTableColumnFlags_WidthFixed, labelWidth);
			ImGui::TableSetupColumn("input", ImGuiTableColumnFlags_WidthStretch);

		}

		/*
		* Prepares a new row with a label, tooltip and setup for
		* the input column.
		*/
		void NewRow(string label, string tooltip)
		{

			ImGui::TableNextRow();
			ImGui::TableSetColumnIndex(0);
			ImGui::AlignTextToFramePadding();
			ImGui::TextUnformatted(label.c_str());
			if (!tooltip.empty() && ImGui::IsItemHovered())
			{
				ImGui::SetTooltip(tooltip.c_str());
			}


			ImGui::TableSetColumnIndex(1);
			ImGui::SetNextItemWidth(-FLT_MIN);	// fill remaining width
		}


		// Construct the GUI for the ai properties.
		void GeneralConfigGui(Config& cnfg)
		{
			ImGuiStyle& style = ImGui::GetStyle();
			float32 contentWidth = ImGui::GetContentRegionAvail().x;
			float32 lwidth = ImGui::CalcTextSize("Auto save chat").x + style.FramePadding.x * 2.0f;
			ImGuiIO& io = ImGui::GetIO();

			ImGui::BeginGroup();
			ImGui::Text("Application version: " OCM_VERSION_STR);
			ImGui::EndGroup();

			Header("Audio", contentWidth, 1.25f);

			if (ImGui::BeginTable("audio config table", 2, ImGuiTableFlags_SizingStretchSame))
			{
				// Setup the table.
				SetupTable(lwidth);

				// Audio output.
				{
					// Display label in table.
					NewRow("Audio output",
						"Audio playback device. Select \"Default\" to use default output");


					if (ImGuiEx::Dropdown(configGuiParams.availableAudioDevices, configGuiParams.audioDeviceIndex))
					{
						cnfg.audioDeviceName = configGuiParams.availableAudioDevices[configGuiParams.audioDeviceIndex];
						OpenComm::SetAudioPlaybackDevice(cnfg.audioDeviceName);
						cnfg.SaveToDisk();
					}

				} // End of Audio output.

				ImGui::EndTable();
			}


			Header("Python", contentWidth, 1.25f);

			if (ImGui::BeginTable("python config table", 2, ImGuiTableFlags_SizingStretchSame))
			{
				// Setup the table.
				SetupTable(lwidth);

				// Python home.
				{
					// Display label in table.
					NewRow("Python home",
						"Path where we may find the Python.dlls on the user's device.\n"
						"Leave empty whenever Python was added to the system path.\n"
						"Application requires restart for changes to take effect.");

					ImGuiInputTextFlags flags = ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_EscapeClearsAll;
					if (ImGui::InputText("##python_home_input", cnfg.pythonHome.data(), cnfg.pythonHome.capacity(), flags))
					{
						cnfg.SaveToDisk();
					};

				} // End of Python home.

				ImGui::EndTable();
			}

			Header("AI", contentWidth, 1.25f);

			if (ImGui::BeginTable("ai config table", 2, ImGuiTableFlags_SizingStretchSame))
			{

				SetupTable(lwidth);

				// AI client.
				{

					NewRow("LLM backend", "The backend to use for LLM interactions.");
					ImGui::PushID("##ai_settings_llm_backend");
					if (Dropdown(configGuiParams.availableLLMBackends, configGuiParams.llmBackendIndex))
					{
						cnfg.llmBackend = static_cast<LLMBackend>(configGuiParams.llmBackendIndex);
						cnfg.SaveToDisk();
					}
					ImGui::PopID();

				} // End of AI client.

				// Auto save LLM Chat.
				{
					NewRow("Auto save chat", "Automatically chat conversations on your device.");
					if (ImGui::RadioButton("##ai_auto_save_chat", cnfg.autoSaveChat))
					{
						cnfg.autoSaveChat = !cnfg.autoSaveChat;
						cnfg.SaveToDisk();
					}
				}

				ImGui::EndTable();
			}

		}

		// Construct GUI for changing gui appearance.
		void AppearanceConfigGui(Config& cnfg)
		{
			// When returns true, user is interacting with the gui.
			if (CreateHueStyleGui(cnfg.guiStyle))
			{

				SetStyleColors(cnfg.guiStyle);
				configGuiParams.isChangingAppearance = true;
			}
			else
			{
				// Otherwise, we check if the user just finished interacting with the gui.
				if (configGuiParams.isChangingAppearance)
				{
					// Try to save to disk, only update state on success.
					// Otherwise try again on next tick.
					if (cnfg.SaveToDisk())
					{
						configGuiParams.isChangingAppearance = false;
					}
				}
			}

		}

		// Construct gui for LLaMa.cpp configuration.
		void LLamaConfigGui(Config& cnfg)
		{
			ImGuiStyle& style = ImGui::GetStyle();
			float32 contentWidth = ImGui::GetContentRegionAvail().x;
			float32 lwidth = ImGui::CalcTextSize("Max context tokens").x + style.FramePadding.x * 2.0f;
			ImGuiIO& io = ImGui::GetIO();

			Header("LLaMa configuration", contentWidth, 1.25f);

			if (ImGui::BeginTable("LLaMaConfigTable", 2, ImGuiTableFlags_SizingStretchSame))
			{
				SetupTable(lwidth);

				// Model path.
				{
					NewRow("Model path",
						"Path to the LLM model. "
						"If left empty, the user will be prompted to select a model when one is required.");

					// Button.
					ImGui::PushStyleVarX(ImGuiStyleVar_ButtonTextAlign, 0);
					ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetColorU32(ImGuiCol_FrameBg));
					if (ImGui::Button(cnfg.llamaConfig.modelpath.c_str(), ImVec2(-FLT_MIN, 0)))
					{
						// Select model from disk.
						if (FileDialogUtils::SelectSingleFileDialog(cnfg.llamaConfig.modelpath, "Model", { "*.gguf" }))
						{
							cnfg.SaveToDisk();
						}
					}
					ImGui::PopStyleColor();
					ImGui::PopStyleVar();

				} // End of model path.


				// Backend.
				{
					NewRow("Backend", "Compute backend for running inference.");

					ImGui::PushID("##backend_dropdown");
					if (Dropdown(configGuiParams.availableLLamaBackends, configGuiParams.llamaBackendIndex))
					{
						// Set backend and save to disk.
						cnfg.llamaConfig.backend = StringToLLamaBackend(configGuiParams.availableLLamaBackends[configGuiParams.llamaBackendIndex]);
						cnfg.SaveToDisk();
					}
					ImGui::PopID();

				} // End of backend.

				// Turn start user.
				{
					NewRow("Turn start user", 
						"Expected format for indicating user turn start.\n" 
						"Full prompt is formatted as <turn_start_user><prompt><turn_end_user><turn_start_model><response><turn_end_model>");

					ImGui::PushID("##turn_start_user_llama");
					if (InputTextBox(cnfg.llamaConfig.turnStartUser, ImVec2(0.0f, 0.0f)))// (ImGui::GetTextLineHeight() + style.FramePadding.y) * 2.0f)))
					{
						cnfg.SaveToDisk();
					}
					ImGui::PopID();

				} // End of turn start user.


				// Turn end user.
				{
					NewRow("Turn end user",
						"Expected format for indicating user turn end.\n"
						"Full prompt is formatted as <turn_start_user><prompt><turn_end_user><turn_start_model><response><turn_end_model>");

					ImGui::PushID("##turn_end_user_llama");
					if (InputTextBox(cnfg.llamaConfig.turnEndUser, ImVec2(0.0f, 0.0f)))// (ImGui::GetTextLineHeight() + style.FramePadding.y) * 2.0f)))
					{
						cnfg.SaveToDisk();
					}
					ImGui::PopID();

				} // End of turn end user.


				// Turn start model.
				{
					NewRow("Turn start model",
						"Expected format for indicating model turn start.\n"
						"Full prompt is formatted as <turn_start_user><prompt><turn_end_user><turn_start_model><response><turn_end_model>");

					ImGui::PushID("##turn_start_model_llama");
					if (InputTextBox(cnfg.llamaConfig.turnStartModel, ImVec2(0.0f, 0.0f)))// (ImGui::GetTextLineHeight() + style.FramePadding.y) * 2.0f)))
					{
						cnfg.SaveToDisk();
					}
					ImGui::PopID();

				} // End of turn start user.


				// Turn end user.
				{
					NewRow("Turn end model",
						"Expected format for indicating model turn end.\n"
						"Full prompt is formatted as <turn_start_user><prompt><turn_end_user><turn_start_model><response><turn_end_model>");

					ImGui::PushID("##turn_end_model_llama");
					if (InputTextBox(cnfg.llamaConfig.turnEndModel, ImVec2(0.0f, 0.0f)))// (ImGui::GetTextLineHeight() + style.FramePadding.y) * 2.0f)))
					{
						cnfg.SaveToDisk();
					}
					ImGui::PopID();

				} // End of turn end user.


				// Seed
				{
					NewRow("Seed", "RNG seed for sampling; fixes reproducibility.");
					ImGuiInputTextFlags flags = ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CharsDecimal;
					if (ImGui::InputScalar("##seed_input", ImGuiDataType_U64, &cnfg.llamaConfig.seed, 0, 0, "%llu", flags))
					{
						cnfg.SaveToDisk();
					}


				} // End of seed.


				// Temperature
				{
					NewRow("Temperature",
						"Softens / sharpens logits.\n"
						"T < 1 sharpens: increases gaps between token probabilities, more deterministic.\n"
						"T > 1 softens: flattens probabilities, more randomness.\n"
						"T = 0 = greedy(always pick argmax; no sampling).");

					if (ImGui::InputFloat("##temperature_input", &cnfg.llamaConfig.temperature, 0, 0, "%.3f", ImGuiInputTextFlags_EnterReturnsTrue))
					{
						cnfg.SaveToDisk();
					}

				} // End of temperature.

				// Top k
				{
					NewRow("Top K",
						"Keep only the k highest - logit tokens before sampling; 0 disables.\n"
						"Lower k = safer, less diverse.");
					ImGuiInputTextFlags flags = ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CharsDecimal;
					if (ImGui::InputScalar("##top_k_input", ImGuiDataType_U32, &cnfg.llamaConfig.top_k, 0, 0, "%u", flags))
					{
						cnfg.SaveToDisk();
					}

				} // End of top k.

				// Top P
				{
					NewRow("Top P", "Nucleus sampling; keep smallest set whose cumulative prob <= p; 1 disables.");
					if (ImGui::InputFloat("##top_p_input", &cnfg.llamaConfig.top_p, 0, 0, "%.3f", ImGuiInputTextFlags_EnterReturnsTrue))
					{
						cnfg.SaveToDisk();
					}

				} // End of top p.

				// Min P
				{
					NewRow("Min P", "Nucleus sampling; keep smallest set whose cumulative prob <= p; 1 disables.");
					if (ImGui::InputFloat("##min_p_input", &cnfg.llamaConfig.min_p, 0, 0, "%.3f", ImGuiInputTextFlags_EnterReturnsTrue))
					{
						cnfg.SaveToDisk();
					}

				} // End of min p.

				// Repeat penalty
				{
					NewRow("Repeat penalty",
						"Penalizes tokens that appeared recently to reduce loops.\n"
						"Larger penalty, stronger anti - repetition."
					);
					if (ImGui::InputFloat("##repeat_penalty_input", &cnfg.llamaConfig.repeatPenalty, 0, 0, "%.3f", ImGuiInputTextFlags_EnterReturnsTrue))
					{
						cnfg.SaveToDisk();
					}

				} // End of repeat penalty.

				// Repeat last n.
				{
					NewRow("Repeat last N",
						"Size of the recent-history window (in tokens) used by the repeat penalty.\n"
						"Larger window = broader memory of what to avoid; 0 disables."
					);
					ImGuiInputTextFlags flags = ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CharsDecimal;
					if (ImGui::InputScalar("##repeat_last_n_input", ImGuiDataType_U32, &cnfg.llamaConfig.repeatLastN, 0, 0, "%u", flags))
					{
						cnfg.SaveToDisk();
					}

				} // End of repeat last n.

				// Max new.
				{
					NewRow("Max new tokens",
						"Upper bound on new tokens the model may generate after the prompt.\n"
						"One token typically equals 3 to 4 characters."
					);
					ImGuiInputTextFlags flags = ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CharsDecimal;
					if (ImGui::InputScalar("##max_new_input", ImGuiDataType_U32, &cnfg.llamaConfig.maxResponseTokens, 0, 0, "%u", flags))
					{
						cnfg.SaveToDisk();
					}

				} // End of max new.


				// Max context tokens.
				{
					NewRow("Max context tokens",
						"Maximum number of tokens used by the context. This includes the generated response."
					);
					ImGuiInputTextFlags flags = ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CharsDecimal;
					if (ImGui::InputScalar("##max_context_tokens", ImGuiDataType_U32, &cnfg.llamaConfig.maxContextTokens, 0, 0, "%u", flags))
					{
						cnfg.SaveToDisk();
					}

				} // End of max context tokens..

				ImGui::EndTable();
			}
		}

		// Construct gui for Gemini configuration.
		void GeminiConfigGui(Config& cnfg)
		{
			ImGuiStyle& style = ImGui::GetStyle();
			float32 contentWidth = ImGui::GetContentRegionAvail().x;
			float32 lwidth = ImGui::CalcTextSize("Max output tokens").x + style.FramePadding.x * 2.0f;
			ImGuiIO& io = ImGui::GetIO();

			Header("Gemini configuration", contentWidth, 1.25f);

			if (ImGui::BeginTable("Gemini config table", 2, ImGuiTableFlags_SizingStretchSame))
			{
				SetupTable(lwidth);

				GeminiConfig& config = cnfg.geminiConfig;

				// Model name.
				{
					NewRow("Model name", "Name of the gemini model for running inference.");

					ImGui::PushID("##model_name_gemini");
					if (InputTextBox(config.modelName))
					{
						cnfg.SaveToDisk();
					}
					ImGui::PopID();

				} // End of model name.


				// API key.
				{
					NewRow("API key", "Personal API key.\n" "https://aistudio.google.com/app/api-keys");

					ImGui::PushID("##gemini_api_key");
					if (InputTextBox(config.apiKey))
					{
						// Set backend and save to disk.
						cnfg.SaveToDisk();
					}
					ImGui::PopID();

				} // End of API key.


				// Max turn history.
				{
					NewRow("Turn history", "Maximum number of turns that are prefixed to a prompt request.");

					ImGuiInputTextFlags flags = ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CharsDecimal;
					if (ImGui::InputScalar("##gemini_turn_history", ImGuiDataType_S32, &config.maxTurnHistory, 0, 0, "%d", flags))
					{
						cnfg.SaveToDisk();
					}

				} // End of max turn history.


				// Base url.
				{

					NewRow("Base URL", "REST API base url.");
					ImGui::PushID("##gemini_base_url");
					if (InputTextBox(config.baseUrl))
					{
						cnfg.SaveToDisk();
					}
					ImGui::PopID();

				} // End of base url.


				// Timeout.
				{
					NewRow("Timeout (sec)", "Request timeout in seconds.");
					ImGuiInputTextFlags flags = ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CharsDecimal;
					if (ImGui::InputScalar("##gemini_request_timeout", ImGuiDataType_S32, &config.timeoutSec, 0, 0, "%d", flags))
					{
						cnfg.SaveToDisk();
					}

				} // End of timeout in seconds.


				// User name.
				{
					NewRow("User name", "User agent name.");
					ImGui::PushID("##gemini_user_agent");
					if (InputTextBox(config.userAgent))
					{
						cnfg.SaveToDisk();
					}
					ImGui::PopID();

				} // End of user name.


				// Temperature.
				{

					NewRow("Temperate",
						"Softens/sharpens logits [0, 2]\n"
						"T < 1 sharpens: increases gaps between token probabilities, more deterministic.\n"
						"T > 1 softens: flattens probabilities, more randomness.\n"
						"T = 0 = greedy (always pick argmax; no sampling)."
					);

					if (ImGui::InputFloat("##gemini_temperature", &config.temperature, 0.0f, 0.0f, "%.3f", ImGuiInputTextFlags_EnterReturnsTrue))
					{
						cnfg.SaveToDisk();
					}
				} // End of temperature.


				// Top p.
				{
					NewRow("Top P", "Nucleus sampling; keep smallest set whose cumulative prob ≤ p; 1 disables [0, 1].");
					if (ImGui::InputFloat("##gemini_top_p", &config.topP, 0.0f, 0.0f, "%.3f", ImGuiInputTextFlags_EnterReturnsTrue))
					{
						cnfg.SaveToDisk();
					}

				} // End of top p.


				// Top k.
				{
					NewRow("Top K",
						"Keep only the k highest-logit tokens before sampling; 0 disables.\n"
						"Lower k = safer, less diverse.");

					ImGuiInputTextFlags flags = ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CharsDecimal;
					if (ImGui::InputScalar("##gemini_top_k", ImGuiDataType_S32, &config.topK, 0, 0, "%d", flags))
					{
						cnfg.SaveToDisk();
					}

				} // End of top k.


				// Max output tokens.
				{
					NewRow("Max output tokens",
						"Maximum number of tokens generated per prompt.\n"
						"Server may cap this value.");

					ImGuiInputTextFlags flags = ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CharsDecimal;
					if (ImGui::InputScalar("##gemini_max_output_tokens", ImGuiDataType_S32, &config.maxOutputTokens, 0, 0, "%d", flags))
					{
						cnfg.SaveToDisk();
					}
				} // End of max output tokens.

				ImGui::EndTable();
			}
		}


		void CreateConfigGui(bool* open)
		{
			if (!ImGui::Begin("Configuration settings", open))
			{
				ImGui::End();
				return;
			}

			// Retrieve the global configuration state.
			Config& cnfg = OpenComm::Config();

			// Check if window is appearing.
			if (ImGui::IsWindowAppearing())
			{
				// Setup LLaMa backend options.
				configGuiParams.availableLLamaBackends.clear();

				std::vector<LLamaBackend> llamaBackends = LLamaBackendSelecter::AvailableBackends();

				int32 i = 0;

				configGuiParams.llamaBackendIndex = 0;
				for (const LLamaBackend& backend : llamaBackends)
				{
					configGuiParams.availableLLamaBackends.push_back(LLamaBackendToString(backend));

					// Set correct index.
					if (backend == cnfg.llamaConfig.backend) configGuiParams.llamaBackendIndex = i;
					i++;
				}

				// Setup LLM client backend options.
				configGuiParams.availableLLMBackends.clear();
				for (int32 i = 0; i < static_cast<int32>(LLMBackend::LLMBackend_SIZE); i++)
				{
					configGuiParams.availableLLMBackends.push_back(LLMBackendToString(static_cast<LLMBackend>(i)));
				}
				configGuiParams.llmBackendIndex = std::clamp(static_cast<int32>(cnfg.llmBackend), 0, static_cast<int32>(LLMBackend::LLMBackend_SIZE));


				// Setup audio playback device options.
				configGuiParams.audioDeviceIndex = 0;
				configGuiParams.availableAudioDevices = OpenComm::EnumerateAudioDevices();

				for (int32 i = 0; i < configGuiParams.availableAudioDevices.size(); i++)
				{
					if (configGuiParams.availableAudioDevices[i] != cnfg.audioDeviceName) continue;

					configGuiParams.audioDeviceIndex = i;
					break;
				}
			}

			static const char* options[] = { "General", "Appearance", "LLaMa", "Gemini" };

			// Construct configuration window.

			ImGuiTableFlags tableFlags = ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_SizingStretchSame;
			if (!ImGui::BeginTable("#config_table", 2, tableFlags, ImVec2(-FLT_MIN, -FLT_MIN)))
			{
				ImGui::End();
				return;
			}

			// Define columns: fixed left, stretch right
			ImGui::TableSetupColumn("Left", ImGuiTableColumnFlags_WidthFixed, 220.0f);
			ImGui::TableSetupColumn("Right", ImGuiTableColumnFlags_WidthStretch);

			// Create the first row.
			ImGui::TableNextRow();

			// Scrollable left list for selecting what properties to adjust.
			ImGui::TableSetColumnIndex(0);
			{
				ImGui::BeginChild("left_list", ImVec2(0, 0), ImGuiChildFlags_Border);
				for (int32 i = 0; i < IM_ARRAYSIZE(options); ++i)
				{
					ImGuiSelectableFlags selectableFlags = ImGuiSelectableFlags_AllowDoubleClick;


					if (ImGui::Selectable(options[i], configGuiParams.propertiesIndex == i, selectableFlags, ImVec2(0, 0)))
					{
						configGuiParams.propertiesIndex = i;
					}
				}
				ImGui::EndChild();
			}

			// Create the properties GUI.
			ImGui::TableSetColumnIndex(1);
			{
				ImGui::BeginChild("right_panel", ImVec2(0, 0), ImGuiChildFlags_Border);

				switch (configGuiParams.propertiesIndex)
				{
				case 0:	// General options.
				{
					GeneralConfigGui(cnfg);
					break;
				}
				case 1:	// Style options.
				{
					AppearanceConfigGui(cnfg);
					break;
				}
				case 2: // LLaMa options.
				{
					LLamaConfigGui(cnfg);
					break;
				}
				case 3: // Gemini options.
				{
					GeminiConfigGui(cnfg);
					break;
				}
				}

				ImGui::EndChild();
			}

			ImGui::EndTable();
			ImGui::End();

		} // End of CreateConfigGui.

	}; // End of namespace ImGuiEx.

}; // End of namespace app.