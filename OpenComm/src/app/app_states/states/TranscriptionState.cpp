#include "TranscriptionState.h"
#include "OpenComm.h"

#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>
#include <algorithm>

#include <iostream>
#include <fstream>

#include "app/gui/widgets/Dropdown.h"

#include "core/debug/Log.h"
#include "app/utilities/PTSFormatUtils.h"
#include "app/utilities/FileDialogUtils.h"
#include "app/utilities/StringUtils.h"
#include "MediaPlayerState.h"

#include "overlays/NotificationOverlay.h"


namespace app
{
	void TranscriptionState::OnLogCallback(Transcription transcription)
	{
		// Put everything in try-catch in case some state was invalidated while the thread was running in the background.
		try
		{
			// Sync with main logic.
			OpenComm::StateMachine().AcquireBgSyncMutex();
			for (const Segment& segment : transcription)
			{
				core::Debug::Log("[%s - %s] %s",
					PTSFormatUtils::MillisecondsToString(segment.start).c_str(),
					PTSFormatUtils::MillisecondsToString(segment.end).c_str(),
					segment.text.c_str());
			}

			OpenComm::StateMachine().ReleaseBgSyncMutex();
		}
		catch (std::exception e) {}

	}

	void TranscriptionState::OnSaveToDiskCallback(string filepath, Transcription transcription)
	{
		// Sync with main logic.
		OpenComm::StateMachine().AcquireBgSyncMutex();
		std::ofstream stream(filepath, std::ios::trunc);

		NotificationOverlayStateParams params;
		params.title = string("Transcription completed");
		params.text = StringUtils::Format("Transcription finished, %d segments were detected.\nData is being written to file %s.", transcription.size(), filepath.c_str());
		params.onContinue = []() {};
		OpenComm::StateMachine().PushState(std::make_unique<NotificationOverlayState>(params));

		if (!stream) goto done;

		// Write all segments and words to file.
		for (const Segment& s : transcription)
		{
			stream << "segment, " << s.start << ", " << s.end << ", " << s.text << std::endl;

			for (const Word& w : s.words)
			{
				stream << "word, " << w.start << ", " << w.end << ", " << w.word << std::endl;
			}
		}

		// Close the file.
		stream.close();


	done:
		OpenComm::StateMachine().ReleaseBgSyncMutex();
	}

	void TranscriptionState::OnAddAsAnnotationsCallback(uint32 actorID, string label, OCMProject* project, Transcription transcription)
	{
		// Put everything in try-catch in case some state was invalidated while the thread was running in the background.
		try
		{
			// Sync with main logic.
			OpenComm::StateMachine().AcquireBgSyncMutex();

			// Find the actor.
			const OCMActorData* actor = project->FindActor(actorID);

			// Add notification for the user.
			NotificationOverlayStateParams params;
			params.title = string("Transcription completed");
			params.text = actor ?
				StringUtils::Format("Transcription for actor %s completed.\n%d segments were detected.\nData was added to the project as annotations.", actor->label, transcription.size()) :
				StringUtils::Format("Transcription completed for unidentified actor (%u).\n%d segments are ignored.", actorID, transcription.size());
			params.onContinue = []() {};

			OpenComm::StateMachine().PushState(std::make_unique<NotificationOverlayState>(params));

			if (!actor) goto done;							// Do not process data if actor unidentified.
			if (transcription.size() == 0) goto done;		// No data to process.


			// Add data for actor.
			project->StartCommandChain();
			for (const Segment& s : transcription)
			{
				Annotation a{};
				a.start = s.start;
				a.end = s.end;
				a.description = s.text;
				a.label = label;

				project->AddAnnotation(actorID, a, a.id);
			}
			project->EndCommandChain();

		done:
			OpenComm::StateMachine().ReleaseBgSyncMutex();
		}
		catch (std::exception e) 
		{
			core::Debug::Log(e.what());
		}
	}


	TranscriptionState::TranscriptionState(OCMProject* project)
		: m_Project(project)
	{

		MenuItem transcribeItem{};
		transcribeItem.label = string(ICON_FA_PEN_TO_SQUARE " Transcribe");
		transcribeItem.enabled = &s_MenuItemEnabled;
		transcribeItem.selected = &m_DisplayAnnotationSettings;
		transcribeItem.onClick = [&]() {};
		transcribeItem.shortcut = {};
		AddMenuItem(m_AnalysisGroupLabel, transcribeItem);



		MenuItem importSegmentsItem{};
		importSegmentsItem.label = string(ICON_FA_FILE_IMPORT " Import segments");
		importSegmentsItem.enabled = &s_MenuItemEnabled;
		importSegmentsItem.selected = &m_DisplayImportSettings;
		importSegmentsItem.onClick = []() {};
		importSegmentsItem.shortcut =
		{
			core::KeyStroke
			{
				core::Key::LeftControl,
				core::KeyState::Down
			},
			core::KeyStroke
			{
				core::Key::I,
				core::KeyState::Pressed
			}
		};
		AddMenuItem(m_AnalysisGroupLabel, importSegmentsItem);
	}

	Transcription TranscriptionState::PostProcess(const Transcription& inTranscription, int32 maxWordDuration, int32 minSegmentGap)
	{
		// No transcription.
		if (inTranscription.size() == 0) return inTranscription;

		// Collect each word in a flat container.
		std::vector<Word> words;

		for (const Segment& s : inTranscription)
		{
			for (const Word& w : s.words)
			{
				int64 start = w.start;
				int64 end = (w.end - w.start) <= maxWordDuration ? w.end : w.start + maxWordDuration; // Crop word to maximum duration. 
				string word = w.word;

				words.emplace_back(start, end, string(word));
			}
		}


		// Output transcription.
		Transcription outTranscription;

		// First word.
		std::vector<Word>::iterator current = words.begin();

		// Prepare initial segment.
		Segment segment{ current->start, current->end, current->word, { current[0] } };


		// Stitch words together into segments.
		while (++current < words.end())
		{
			// Check if exceeded word gap.
			if (current->start - segment.end > minSegmentGap)
			{
				outTranscription.push_back(segment);
				segment = Segment{ current->start, current->end, current->word, { current[0] } };
				continue;
			}

			// Append word to segment.
			segment.end = current->end;
			segment.text += string(" ") + current->word;
			segment.words.push_back(current[0]);
		}

		// We always end with the final segment needed to be added to the transcription.
		outTranscription.push_back(segment);


		return outTranscription;
	}

	Transcription TranscriptionState::Transcribe(const TranscriptionParams& params, const AudioData& audioData, int32 maxWordDuration, int32 minSegmentGap)
	{
		Transcription transcription = TextToSpeech::Transcribe(audioData, params);
		return PostProcess(transcription, maxWordDuration, minSegmentGap);
	}


	void TranscriptionState::OnEnable(void* usrPtr)
	{

	}

	void TranscriptionState::OnDisable(void* usrPtr)
	{

	}


	bool TranscriptionState::HandleInput(float64 dt)
	{
		return false;
	}

	void TranscriptionState::Tick(float64 dt)
	{

	}

	void TranscriptionState::Draw(float64 dt)
	{

	}

	void TranscriptionState::Gui(float64 dt)
	{

		if (m_DisplayAnnotationSettings)
		{
			// Create a window with all the settings for performing text transcriptions.
			if (ImGui::Begin("Transcribe", &m_DisplayAnnotationSettings, ImGuiWindowFlags_NoDocking))
			{

				string languageLabel("Language");
				string modelLabel("Model");
				string batchSizeLabel("Batch size");
				string vadOnsetLabel("Vad onset");
				string vadOffsetLabel("Vad offset");
				string cudaLabel("GPU accel.");
				string nbThreadsLabel("# Threads");

				string actorLabel("Actor");
				string outputTypeLabel("Output as");
				string addAnnotationLabel("Add label");

				string maxWordDurationLabel("Max word duration");
				string minSegmentGapLabel("Max word gap");

				float32 maxLabelWidth = ImGui::CalcTextSize(languageLabel.c_str()).x;
				maxLabelWidth = std::max(maxLabelWidth, ImGui::CalcTextSize(modelLabel.c_str()).x);
				maxLabelWidth = std::max(maxLabelWidth, ImGui::CalcTextSize(batchSizeLabel.c_str()).x);
				maxLabelWidth = std::max(maxLabelWidth, ImGui::CalcTextSize(vadOnsetLabel.c_str()).x);
				maxLabelWidth = std::max(maxLabelWidth, ImGui::CalcTextSize(vadOffsetLabel.c_str()).x);
				maxLabelWidth = std::max(maxLabelWidth, ImGui::CalcTextSize(cudaLabel.c_str()).x);
				maxLabelWidth = std::max(maxLabelWidth, ImGui::CalcTextSize(nbThreadsLabel.c_str()).x);
				maxLabelWidth = std::max(maxLabelWidth, ImGui::CalcTextSize(actorLabel.c_str()).x);
				maxLabelWidth = std::max(maxLabelWidth, ImGui::CalcTextSize(outputTypeLabel.c_str()).x);
				maxLabelWidth = std::max(maxLabelWidth, ImGui::CalcTextSize(addAnnotationLabel.c_str()).x);
				maxLabelWidth = std::max(maxLabelWidth, ImGui::CalcTextSize(maxWordDurationLabel.c_str()).x);
				maxLabelWidth = std::max(maxLabelWidth, ImGui::CalcTextSize(minSegmentGapLabel.c_str()).x);

				ImGuiWindow* window = ImGui::GetCurrentWindow();
				ImDrawList* drawlist = window->DrawList;
				ImGuiStyle& style = ImGui::GetStyle();
				maxLabelWidth += (style.ItemSpacing.x + style.FramePadding.x) * 2.0f;


				ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y + style.FramePadding.y));
				ImVec2 headerPos = ImGui::GetCursorScreenPos();
				ImVec2 headerSize = ImGui::CalcTextSize("Transcription settings") + style.FramePadding * 2.0f;
				drawlist->AddRectFilled(headerPos, headerPos + headerSize, ImGui::GetColorU32(ImGuiCol_Header), style.FrameRounding);
				ImGui::Text("Transcription settings");
				ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y + style.FramePadding.y));

				ImGui::BeginGroup();
				ImGui::PushID(languageLabel.c_str());
				ImGui::Text(languageLabel.c_str());
				ImGui::SameLine(maxLabelWidth);
				ImGuiEx::Dropdown(TextToSpeech::s_Lanaguages, m_LanguageIndex);
				ImGui::PopID();
				ImGui::EndGroup();
				if (ImGui::IsItemHovered())
				{
					ImGui::SetTooltip("Spoken language in the audio to transcribe.");
				}


				ImGui::BeginGroup();
				ImGui::PushID(modelLabel.c_str());
				ImGui::Text(modelLabel.c_str());
				ImGui::SameLine(maxLabelWidth);
				ImGuiEx::Dropdown(TextToSpeech::s_Models, m_ModelIndex);
				ImGui::PopID();
				ImGui::EndGroup();
				if (ImGui::IsItemHovered())
				{
					ImGui::SetTooltip("Model used for transcription. Please refer to \nhttps://huggingface.co/collections/Systran/faster-whisper-6867ecec0e757ee14896e2d3 \nfor more information on the various models.");
				}


				ImGui::BeginGroup();
				ImGui::PushID(vadOnsetLabel.c_str());
				ImGui::Text(vadOnsetLabel.c_str());
				ImGui::SameLine(maxLabelWidth);
				if (ImGui::InputFloat("", &m_VadOnset))
				{
					m_VadOnset = std::clamp(m_VadOnset, 0.0f, 1.0f);
				}
				ImGui::PopID();
				ImGui::EndGroup();
				if (ImGui::IsItemHovered())
				{
					ImGui::SetTooltip("Probability threshold that marks the start of speech.\nReduce this if speech is not being detected.");
				}


				ImGui::BeginGroup();
				ImGui::PushID(vadOffsetLabel.c_str());
				ImGui::Text(vadOffsetLabel.c_str());
				ImGui::SameLine(maxLabelWidth);
				if (ImGui::InputFloat("", &m_VadOffset))
				{
					m_VadOffset = std::clamp(m_VadOffset, 0.0f, 1.0f);
				}
				ImGui::PopID();
				ImGui::EndGroup();
				if (ImGui::IsItemHovered())
				{
					ImGui::SetTooltip("Probability threshold that marks the end of speech.\nReduce this if speech is not being detected.");
				}


				ImGui::BeginGroup();
				ImGui::PushID(batchSizeLabel.c_str());
				ImGui::Text(batchSizeLabel.c_str());
				ImGui::SameLine(maxLabelWidth);
				ImGui::SliderInt("", &m_BatchSize, 1, 32);
				ImGui::PopID();
				ImGui::EndGroup();
				if (ImGui::IsItemHovered())
				{
					ImGui::SetTooltip("Total number of audio chuncks decoded in parallel.\nUse a smaller batch size to reduce memory requirements.");
				}

				ImGui::BeginGroup();
				ImGui::PushID(nbThreadsLabel.c_str());
				ImGui::Text(nbThreadsLabel.c_str());
				ImGui::SameLine(maxLabelWidth);
				ImGui::SliderInt("", &m_NbThreads, 1, 64);
				ImGui::PopID();
				ImGui::EndGroup();
				if (ImGui::IsItemHovered())
				{
					ImGui::SetTooltip("Number of inference threads. Ignored when using cuda.");
				}


				ImGui::BeginGroup();
				ImGui::PushID(cudaLabel.c_str());
				ImGui::Text(cudaLabel.c_str());
				ImGui::SameLine(maxLabelWidth);
				if (ImGui::RadioButton("", m_UseCuda))
				{
					m_UseCuda = !m_UseCuda;
				}
				ImGui::PopID();
				ImGui::EndGroup();
				if (ImGui::IsItemHovered())
				{
					ImGui::SetTooltip("Use CUDA backend for accelerated transcription times.\nOnly works on devices with NVIDIA GPUs.");
				}

				ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y + style.FramePadding.y));
				headerPos = ImGui::GetCursorScreenPos();
				headerSize = ImGui::CalcTextSize("Post processing") + style.FramePadding * 2.0f;
				drawlist->AddRectFilled(headerPos, headerPos + headerSize, ImGui::GetColorU32(ImGuiCol_Header), style.FrameRounding);
				ImGui::Text("Post processing");
				ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y + style.FramePadding.y));

				ImGui::BeginGroup();
				ImGui::PushID(maxWordDurationLabel.c_str());
				ImGui::Text(maxWordDurationLabel.c_str());
				ImGui::SameLine(maxLabelWidth);
				ImGui::InputInt("", &m_MaxWordDuration, 0, 0, ImGuiInputTextFlags_EnterReturnsTrue);
				ImGui::PopID();
				ImGui::EndGroup();
				if (ImGui::IsItemHovered())
				{
					ImGui::SetTooltip(
						"Maximum word duration in milliseconds. Words can have long trailing empty spaces."
						"They are cropped to fit within a 650ms timespan."
					);
				}

				ImGui::BeginGroup();
				ImGui::PushID(minSegmentGapLabel.c_str());
				ImGui::Text(minSegmentGapLabel.c_str());
				ImGui::SameLine(maxLabelWidth);
				ImGui::InputInt("", &m_MinSegmentGap, 0, 0, ImGuiInputTextFlags_EnterReturnsTrue);
				ImGui::PopID();
				ImGui::EndGroup();
				if (ImGui::IsItemHovered())
				{
					ImGui::SetTooltip("Minimum time between two words to be assigned to separate speech segments.");
				}


				ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y + style.FramePadding.y));
				headerPos = ImGui::GetCursorScreenPos();
				headerSize = ImGui::CalcTextSize("Other settings") + style.FramePadding * 2.0f;
				drawlist->AddRectFilled(headerPos, headerPos + headerSize, ImGui::GetColorU32(ImGuiCol_Header), style.FrameRounding);
				ImGui::Text("Other settings");
				ImGui::Dummy(ImVec2(0.0f, style.ItemSpacing.y + style.FramePadding.y));


				// Select actor.
				std::vector<uint32> actorIDs{};
				std::vector<string> actorLabels{};
				for (const OCMActorData& actor : m_Project->Actors())
				{
					actorIDs.push_back(actor.actorID);
					actorLabels.push_back(actor.label);
				}

				ImGui::BeginDisabled(actorLabels.size() == 0);
				ImGui::BeginGroup();
				ImGui::PushID(actorLabel.c_str());
				ImGui::Text(actorLabel.c_str());
				ImGui::SameLine(maxLabelWidth);

				m_ActorIndex = std::clamp(m_ActorIndex, 0, std::max(0, (int32)actorLabels.size() - 1));
				ImGuiEx::Dropdown(actorLabels, m_ActorIndex);

				ImGui::PopID();
				ImGui::EndGroup();
				ImGui::EndDisabled();


				// Enable user to transcribe.
				ImGui::BeginGroup();
				ImGui::PushID(outputTypeLabel.c_str());
				ImGui::Text(outputTypeLabel.c_str());
				ImGui::SameLine(maxLabelWidth);

				ImGuiEx::Dropdown(m_TranscriptionOutputOptions, m_OutputOptionIndex);

				ImGui::PopID();
				ImGui::EndGroup();


				// Enable user to select a label to add to the annotations.
				ImGui::BeginDisabled(m_OutputOptionIndex != 0);
				ImGui::BeginGroup();
				ImGui::PushID(addAnnotationLabel.c_str());
				ImGui::Text(addAnnotationLabel.c_str());
				ImGui::SameLine(maxLabelWidth);

				m_AnnotationLabelIndex = std::clamp(m_AnnotationLabelIndex, 0, (int32)m_Project->labels().size());
				ImGuiEx::Dropdown(m_Project->labels(), m_AnnotationLabelIndex);

				ImGui::PopID();
				ImGui::EndGroup();
				ImGui::EndDisabled();

				float32 bwidth = ImGui::GetItemRectSize().x;
				ImGui::Dummy(ImVec2(0.0f, (style.ItemSpacing.y + style.FramePadding.y) * 2.0f));
				// Add button for transcription.
				if (ImGui::Button("Transcribe", ImVec2(bwidth, 0.0f)))
				{
					TranscriptionParams params{};
					params.batchSize = m_BatchSize;
					params.cuda = m_UseCuda;
					params.language = TextToSpeech::s_Lanaguages[m_LanguageIndex];
					params.model = TextToSpeech::s_Models[m_ModelIndex];
					params.nbThreads = m_NbThreads;
					params.vadOffset = m_VadOffset;
					params.vadOnset = m_VadOnset;

					// Retrieve the audio from the actor.
					MediaPlayerState* state = OpenComm::StateMachine().FindState<MediaPlayerState>();

					// No media player.
					if (!state) goto end;

					// Find media player.
					const uint32 actorID = actorIDs[m_ActorIndex];
					const OCMActorData* actor = m_Project->FindActor(actorID);
					if (!actor) goto end;

					// Retrieve audio data.
					AudioData audioData;
					if (!state->GetAudioData(actor->mediaPlayerID, audioData)) goto end;


					// Prepare for the correct output type.
					if (m_OutputOptionIndex == 0)				// Add as annotations.
					{
						// Create and detatch thread from main thread.
						std::thread(
							[](AudioData audioData, TranscriptionParams params, uint32 actorID, string label, OCMProject* project, int32 maxWordDuration, int32 minSegmentGap)
							{
								// Transcribe audio.
								Transcription transcription = Transcribe(params, audioData, maxWordDuration, minSegmentGap);
								// Add data to project.
								OnAddAsAnnotationsCallback(actorID, label, project, transcription);
							},
							audioData, params, actorID, m_Project->labels()[m_AnnotationLabelIndex], m_Project, m_MaxWordDuration, m_MinSegmentGap).detach();
					}
					else if (m_OutputOptionIndex == 1)			// Output to file.
					{
						// Select a save file first.
						string path;
						if (!FileDialogUtils::SelectSaveFileDialog(path, string(), string("Save file"), { string("*.txt") }))
							goto end;

						// Create and detatch thread from main thread.
						std::thread(
							[](AudioData audioData, TranscriptionParams params, string path, int32 maxWordDuration, int32 minSegmentGap)
							{
								// Transcribe audio.
								Transcription transcription = Transcribe(params, audioData, maxWordDuration, minSegmentGap);
								// Add data to project.
								OnSaveToDiskCallback(path, transcription);
							},
							audioData, params, path, m_MaxWordDuration, m_MinSegmentGap).detach();

					}
					else if (m_OutputOptionIndex == 2)			// Output to disk.
					{
						// Create and detatch thread from main thread.
						std::thread(
							[](AudioData audioData, TranscriptionParams params, int32 maxWordDuration, int32 minSegmentGap)
							{
								// Transcribe audio.
								Transcription transcription = Transcribe(params, audioData, maxWordDuration, minSegmentGap);
								// Add data to project.
								OnLogCallback(transcription);
							},
							audioData, params, m_MaxWordDuration, m_MinSegmentGap).detach();
					}

					NotificationOverlayStateParams overlayParams{};
					overlayParams.title = string("Notification");
					overlayParams.text = string(
						"Transcription is running in the background. Note that this may take a couple of minutes. You will be notified when the transcription is available."
					);
					overlayParams.onContinue = []() {};
					OpenComm::StateMachine().PushState(std::make_unique<NotificationOverlayState>(overlayParams));
				}

			}

		end:
			ImGui::End();

		}


		if (m_DisplayImportSettings)
		{
			if (ImGui::Begin("Import transcription", &m_DisplayImportSettings, ImGuiWindowFlags_NoDocking))
			{
				string actorLabel("Actor");
				string addAnnotationLabel("Add label");

				float32 maxLabelWidth = ImGui::CalcTextSize(actorLabel.c_str()).x;
				maxLabelWidth = std::max(maxLabelWidth, ImGui::CalcTextSize(addAnnotationLabel.c_str()).x);

				// Select actor.
				std::vector<uint32> actorIDs{};
				std::vector<string> actorLabels{};
				for (const OCMActorData& actor : m_Project->Actors())
				{
					actorIDs.push_back(actor.actorID);
					actorLabels.push_back(actor.label);
				}

				ImGui::BeginDisabled(actorLabels.size() == 0);
				ImGui::BeginGroup();
				ImGui::PushID(actorLabel.c_str());
				ImGui::Text(actorLabel.c_str());
				ImGui::SameLine(maxLabelWidth);

				m_ActorIndex = std::clamp(m_ActorIndex, 0, std::max(0, (int32)actorLabels.size() - 1));
				ImGuiEx::Dropdown(actorLabels, m_ActorIndex);

				ImGui::PopID();
				ImGui::EndGroup();
				ImGui::EndDisabled();

				// Enable user to select a label to add to the annotations.
				ImGui::BeginDisabled(m_OutputOptionIndex != 0);
				ImGui::BeginGroup();
				ImGui::PushID(addAnnotationLabel.c_str());
				ImGui::Text(addAnnotationLabel.c_str());
				ImGui::SameLine(maxLabelWidth);

				m_AnnotationLabelIndex = std::clamp(m_AnnotationLabelIndex, 0, (int32)m_Project->labels().size());
				ImGuiEx::Dropdown(m_Project->labels(), m_AnnotationLabelIndex);

				ImGui::PopID();
				ImGui::EndGroup();
				ImGui::EndDisabled();

				ImGuiStyle& style = ImGui::GetStyle();

				float32 bwidth = ImGui::GetItemRectSize().x;
				ImGui::Dummy(ImVec2(0.0f, (style.ItemSpacing.y + style.FramePadding.y) * 2.0f));
				// Add button for transcription.
				if (ImGui::Button("Import", ImVec2(bwidth, 0.0f)))
				{
					// Select file.
					string path;
					if (!FileDialogUtils::SelectSingleFileDialog(path, "file", { "*.txt", "*.json" })) return;

					// Open file.
					std::ifstream f(path);
					if (!f.is_open()) return;

					// Parse file.
					json data = json::parse(f);
					if (data.is_discarded()) return;

					// Load segments.
					std::vector<json> segments = data.get<std::vector<json>>();

					Transcription transcription{};

					// Go over each of the segments.
					for (json& segment : segments)
					{
						// Extract each of the properties.
						std::vector<json> properties = segment.get<std::vector<json>>();

						// Check for right data types.
						if (!properties[0].is_number_integer()) continue;
						if (!properties[1].is_number_integer()) continue;
						if (!properties[2].is_string()) continue;
						if (!properties[3].is_array()) continue;

						// Construct segment.
						Segment s{};

						s.start = properties[0].get<int64>();
						s.end = properties[1].get<int64>();
						s.text = properties[2].get<string>();
						std::vector<json> words = properties[3].get<std::vector<json>>();

						// Parse each of the words.
						for (json& word : words)
						{
							// Extract word properties.
							std::vector<json> wprops = word.get<std::vector<json>>();

							// Check for right data types.
							if (!wprops[0].is_number_integer()) continue;
							if (!wprops[1].is_number_integer()) continue;
							if (!wprops[2].is_string()) continue;

							// Construct word.
							Word w{};

							w.start = wprops[0].get<int64>();
							w.end = wprops[1].get<int64>();
							w.word = wprops[2].get<string>();

							s.words.push_back(w);
						}

						// Add segment to transcription.
						transcription.push_back(s);
					}

					transcription = PostProcess(transcription, m_MaxWordDuration, m_MinSegmentGap);

					uint32 actorID = actorIDs[m_ActorIndex];
					string label = m_Project->labels()[m_AnnotationLabelIndex];

					// Find the actor.
					const OCMActorData* actor = m_Project->FindActor(actorID);

					if (!actor) return;								// Do not process data if actor unidentified.
					if (transcription.size() == 0) return;			// No data to process.


					// Add data for actor.
					m_Project->StartCommandChain();
					for (const Segment& s : transcription)
					{
						Annotation a{};
						a.start = s.start;
						a.end = s.end;
						a.description = s.text;
						a.label = label;

						m_Project->AddAnnotation(actorID, a, a.id);
					}
					m_Project->EndCommandChain();
				}

			}
			ImGui::End();
		}
	}

}; // End of namespace app.